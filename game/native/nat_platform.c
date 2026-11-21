/*
 * nat_platform.c -- the platform layer of the native build (see nat_platform.h): threads, message queues and events, the audio
 * interface, controllers, rumble and the Controller Pak, all on native objects and host memory. No emulated memory, no N64 address.
 *
 * Threads. libultra schedules by priority: the highest-priority runnable thread runs, equal priorities take turns only when the
 * running one blocks, stops or yields, a started (or re-prioritised) thread of higher priority preempts the caller at once. Waking
 * a thread through a message does not preempt (libultra's osSendMesg only enqueues it). Here every OSThread has a host thread, but
 * a baton under one mutex lets exactly one of them run: g_cur. Every switch happens inside an os* call, in the order the rules
 * above give, so the hand-off order of the audio, game and frame threads is the same on every run and every host. The host
 * program's own thread is registered the first time any thread call is made: id 0, priority 0 (the idle thread).
 *
 * Message queues keep the semantics of game/core/os_shim.c: send appends, jam prepends, receive pops the oldest, the queue is a
 * ring over the caller's buffer. They add the blocked-thread lists (mtqueue: receivers, fullqueue: senders) and a blocking call
 * parks the thread when another thread can run. When none can (os_shim's single-threaded case, or every other thread is parked),
 * the call returns -1 and warns once, exactly as os_shim does: nothing could ever satisfy it.
 */
#include "native/nat_platform.h"

#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ======================================================================== scheduler */
typedef struct HostT {
    pthread_t th;
    pthread_cond_t cv;
    int launched;
} HostT;

#define MAX_THREADS 64
static pthread_mutex_t g_mu = PTHREAD_MUTEX_INITIALIZER;
static OSThread *g_all[MAX_THREADS];
static int g_nall;
static OSThread *g_cur;
static OSThread g_main;
static HostT g_main_host;
static uint64_t g_seq;
static int g_inited;

static HostT *host_of(OSThread *t)
{
    if (!t->host) {
        HostT *h = (HostT *)calloc(1, sizeof *h);
        if (!h) abort();
        pthread_cond_init(&h->cv, NULL);
        t->host = h;
    }
    return (HostT *)t->host;
}

static void reg(OSThread *t)
{
    for (int i = 0; i < g_nall; i++) if (g_all[i] == t) return;
    if (g_nall >= MAX_THREADS) { fprintf(stderr, "nat_platform: more than %d threads\n", MAX_THREADS); abort(); }
    g_all[g_nall++] = t;
}

static void unreg(OSThread *t)
{
    for (int i = 0; i < g_nall; i++)
        if (g_all[i] == t) { g_all[i] = g_all[--g_nall]; return; }
}

static void ensure_init(void)       /* called with g_mu held */
{
    if (g_inited) return;
    g_inited = 1;
    memset(&g_main, 0, sizeof g_main);
    g_main.state = OS_STATE_RUNNING;
    g_main.id = 0;
    g_main.priority = 0;
    g_main.seq = ++g_seq;
    g_main_host.launched = 1;
    pthread_cond_init(&g_main_host.cv, NULL);
    g_main.host = &g_main_host;
    reg(&g_main);
    g_cur = &g_main;
}

static OSThread *pick(void)         /* highest priority, then the one that became runnable first */
{
    OSThread *best = NULL;
    for (int i = 0; i < g_nall; i++) {
        OSThread *t = g_all[i];
        if (t->state != OS_STATE_RUNNABLE && t->state != OS_STATE_RUNNING) continue;
        if (!best || t->priority > best->priority || (t->priority == best->priority && t->seq < best->seq)) best = t;
    }
    return best;
}

static int other_runnable(OSThread *me)
{
    for (int i = 0; i < g_nall; i++)
        if (g_all[i] != me && g_all[i]->state == OS_STATE_RUNNABLE) return 1;
    return 0;
}

/* wait-queue lists: by priority, FIFO among equals; the head is the thread that gets the next message */
static void q_push(OSThread **head, OSThread *t)
{
    OSThread **pp = head;
    while (*pp && (*pp)->priority >= t->priority) pp = &(*pp)->next;
    t->next = *pp;
    *pp = t;
}
static OSThread *q_pop(OSThread **head)
{
    OSThread *t = *head;
    if (t) { *head = t->next; t->next = NULL; }
    return t;
}
static void q_remove(OSThread **head, OSThread *t)
{
    for (OSThread **pp = head; *pp; pp = &(*pp)->next)
        if (*pp == t) { *pp = t->next; t->next = NULL; return; }
}

static int q_has(OSThread *head, OSThread *t)
{
    for (; head; head = head->next) if (head == t) return 1;
    return 0;
}

static void *thread_main(void *p);

static void dispatch(OSThread *n)   /* make n the running thread; g_mu held */
{
    HostT *h = host_of(n);
    g_cur = n;
    n->state = OS_STATE_RUNNING;
    if (!h->launched) {
        h->launched = 1;
        n->flags &= (uint16_t)~OS_FLAG_EXITED;
        if (pthread_create(&h->th, NULL, thread_main, n) != 0) { perror("pthread_create"); abort(); }
        pthread_detach(h->th);
    } else {
        pthread_cond_signal(&h->cv);
    }
}

/* every thread parked on a queue forever: wake the best one with -1 (the os_shim answer) */
static OSThread *deadlock_break(void)
{
    OSThread *best = NULL;
    for (int i = 0; i < g_nall; i++) {
        OSThread *t = g_all[i];
        if (t->state != OS_STATE_WAITING) continue;
        if (!best || t->priority > best->priority || (t->priority == best->priority && t->seq < best->seq)) best = t;
    }
    if (best) {
        OSMesgQueue *mq = best->queue;
        if (mq) { q_remove(&mq->mtqueue, best); q_remove(&mq->fullqueue, best); }
        best->queue = NULL;
        best->wake = -1;
        best->state = OS_STATE_RUNNABLE;
        best->seq = ++g_seq;
    }
    return best;
}

/* The caller holds the baton and has set its own state (RUNNING stays RUNNING: it competes; anything else: it gave up the CPU).
 * Switches to the best thread and, unless the caller exited, parks the caller until the baton comes back. g_mu held. */
static void resched(OSThread *me, int exited)
{
    OSThread *n = pick();
    if (!n) n = deadlock_break();
    if (!n) { g_cur = NULL; return; }
    if (n == me) { me->state = OS_STATE_RUNNING; g_cur = me; return; }
    if (me->state == OS_STATE_RUNNING) { me->state = OS_STATE_RUNNABLE; me->seq = ++g_seq; }
    dispatch(n);
    if (exited) return;
    HostT *mh = host_of(me);
    while (g_cur != me) pthread_cond_wait(&mh->cv, &g_mu);
}

static void *thread_main(void *p)
{
    OSThread *t = (OSThread *)p;
    HostT *h = host_of(t);
    pthread_mutex_lock(&g_mu);
    while (g_cur != t) pthread_cond_wait(&h->cv, &g_mu);
    pthread_mutex_unlock(&g_mu);
    t->entry(t->arg);
    pthread_mutex_lock(&g_mu);
    t->state = OS_STATE_STOPPED;
    t->flags |= OS_FLAG_EXITED;
    h->launched = 0;
    resched(t, 1);
    pthread_mutex_unlock(&g_mu);
    return NULL;
}

OSThread *nat_thread_current(void)
{
    pthread_mutex_lock(&g_mu);
    ensure_init();
    OSThread *t = g_cur;
    pthread_mutex_unlock(&g_mu);
    return t;
}

void osCreateThread(OSThread *t, int32_t id, void (*entry)(void *), void *arg, void *stack_top, int32_t pri)
{
    (void)stack_top;                    /* the host thread has its own stack: no emulated frame */
    pthread_mutex_lock(&g_mu);
    ensure_init();
    void *host = t->host;                           /* the scheduler's record survives a re-create */
    memset(t, 0, sizeof *t);
    t->host = host;
    t->id = id;
    t->priority = pri;
    t->entry = entry;
    t->arg = arg;
    t->state = OS_STATE_STOPPED;
    reg(t);
    pthread_mutex_unlock(&g_mu);
}

void osStartThread(OSThread *t)
{
    pthread_mutex_lock(&g_mu);
    ensure_init();
    OSThread *me = g_cur;
    if (t->state == OS_STATE_STOPPED) {
        if (t->queue) {
            t->state = OS_STATE_WAITING;            /* it was parked on a queue when stopped */
        } else {
            t->state = OS_STATE_RUNNABLE;
            t->seq = ++g_seq;
            if (t->priority > me->priority) resched(me, 0);
        }
    }
    pthread_mutex_unlock(&g_mu);
}

void osStopThread(OSThread *t)
{
    pthread_mutex_lock(&g_mu);
    ensure_init();
    OSThread *me = g_cur;
    if (!t) t = me;
    if (t->state == OS_STATE_STOPPED) { pthread_mutex_unlock(&g_mu); return; }
    int was_running = t == me;
    t->state = OS_STATE_STOPPED;
    if (was_running) resched(me, 0);                /* returns when started again */
    pthread_mutex_unlock(&g_mu);
}

void osDestroyThread(OSThread *t)
{
    pthread_mutex_lock(&g_mu);
    ensure_init();
    OSThread *me = g_cur;
    if (!t) t = me;
    if (t->queue) { q_remove(&t->queue->mtqueue, t); q_remove(&t->queue->fullqueue, t); t->queue = NULL; }
    t->state = OS_STATE_STOPPED;
    if (t == me) {
        t->flags |= OS_FLAG_EXITED;
        host_of(t)->launched = 0;
        unreg(t);
        resched(t, 1);
        pthread_mutex_unlock(&g_mu);
        if (t != &g_main) pthread_exit(NULL);
        return;
    }
    unreg(t);
    pthread_mutex_unlock(&g_mu);
}

void osYieldThread(void)
{
    pthread_mutex_lock(&g_mu);
    ensure_init();
    OSThread *me = g_cur;
    me->seq = ++g_seq;                              /* behind its equals */
    resched(me, 0);
    pthread_mutex_unlock(&g_mu);
}

int32_t osGetThreadId(OSThread *t)
{
    if (!t) t = nat_thread_current();
    return t->id;
}

int32_t osGetThreadPri(OSThread *t)
{
    if (!t) t = nat_thread_current();
    return t->priority;
}

void osSetThreadPri(OSThread *t, int32_t pri)
{
    pthread_mutex_lock(&g_mu);
    ensure_init();
    OSThread *me = g_cur;
    if (!t) t = me;
    t->priority = pri;
    if (t->queue) {                                 /* a wait queue is ordered by priority: re-insert */
        OSMesgQueue *mq = t->queue;
        OSThread **list = q_has(mq->mtqueue, t) ? &mq->mtqueue : &mq->fullqueue;
        q_remove(list, t);
        q_push(list, t);
    }
    resched(me, 0);
    pthread_mutex_unlock(&g_mu);
}

/* ======================================================================== message queues */
void osCreateMesgQueue(OSMesgQueue *mq, OSMesg *msg, int32_t count)
{
    mq->mtqueue = NULL;
    mq->fullqueue = NULL;
    mq->validCount = 0;
    mq->first = 0;
    mq->msgCount = count;
    mq->msg = msg;
}

static void warn_block(const char *op)
{
    static int once[2];
    int i = op[0] == 's' ? 0 : 1;
    if (!once[i]) {
        once[i] = 1;
        fprintf(stderr, "nat_platform: %s with OS_MESG_BLOCK would block forever (no other thread can run); returning -1\n", op);
    }
}

/* park the calling thread on a list of mq; returns 0 when woken by the other side, -1 when woken by a deadlock break. g_mu held */
static int park(OSMesgQueue *mq, OSThread **list)
{
    OSThread *me = g_cur;
    me->wake = 0;
    me->queue = mq;
    me->state = OS_STATE_WAITING;
    q_push(list, me);
    resched(me, 0);
    return me->wake;
}

static void wake_one(OSMesgQueue *mq, OSThread **list)
{
    (void)mq;
    OSThread *t = q_pop(list);
    if (!t) return;
    t->queue = NULL;
    if (t->state == OS_STATE_WAITING) { t->state = OS_STATE_RUNNABLE; t->seq = ++g_seq; }
    /* a stopped thread (stopped while parked) stays stopped: the message it was woken for is its to take when it runs again */
}

static int32_t send_common(OSMesgQueue *mq, OSMesg msg, int32_t flag, int jam)
{
    int32_t rc = 0;
    pthread_mutex_lock(&g_mu);
    ensure_init();
    while (mq->validCount >= mq->msgCount) {
        if (flag == OS_MESG_BLOCK && other_runnable(g_cur)) {
            if (park(mq, &mq->fullqueue) < 0) { rc = -1; goto out; }
            continue;
        }
        if (flag == OS_MESG_BLOCK) warn_block("send");
        rc = -1;
        goto out;
    }
    if (jam) {
        mq->first = (mq->first + mq->msgCount - 1) % mq->msgCount;
        mq->msg[mq->first] = msg;
    } else {
        int32_t last = (mq->first + mq->validCount) % mq->msgCount;
        mq->msg[last] = msg;
    }
    mq->validCount++;
    wake_one(mq, &mq->mtqueue);
out:
    pthread_mutex_unlock(&g_mu);
    return rc;
}

int32_t osSendMesg(OSMesgQueue *mq, OSMesg msg, int32_t flag) { return send_common(mq, msg, flag, 0); }
int32_t osJamMesg(OSMesgQueue *mq, OSMesg msg, int32_t flag) { return send_common(mq, msg, flag, 1); }

int32_t osRecvMesg(OSMesgQueue *mq, OSMesg *msg, int32_t flag)
{
    int32_t rc = 0;
    pthread_mutex_lock(&g_mu);
    ensure_init();
    while (mq->validCount == 0) {
        if (flag == OS_MESG_BLOCK && other_runnable(g_cur)) {
            if (park(mq, &mq->mtqueue) < 0) { rc = -1; goto out; }
            continue;
        }
        if (flag == OS_MESG_BLOCK) warn_block("recv");
        rc = -1;
        goto out;
    }
    if (msg) *msg = mq->msg[mq->first];
    mq->first = (mq->first + 1) % mq->msgCount;
    mq->validCount--;
    wake_one(mq, &mq->fullqueue);
out:
    pthread_mutex_unlock(&g_mu);
    return rc;
}

/* ======================================================================== events, VI retrace, clock */
static struct { OSMesgQueue *mq; OSMesg msg; } s_events[OS_NUM_EVENTS];

void osSetEventMesg(OSEvent e, OSMesgQueue *mq, OSMesg m)
{
    if (e >= OS_NUM_EVENTS) { fprintf(stderr, "nat_platform: osSetEventMesg: bad event %u\n", e); abort(); }
    s_events[e].mq = mq;
    s_events[e].msg = m;
}

void nat_post_event(OSEvent e)
{
    if (e >= OS_NUM_EVENTS) { fprintf(stderr, "nat_platform: nat_post_event: bad event %u\n", e); abort(); }
    if (s_events[e].mq) osSendMesg(s_events[e].mq, s_events[e].msg, OS_MESG_NOBLOCK);
}

static OSMesgQueue *s_vi_mq;
static OSMesg s_vi_msg;
static uint32_t s_vi_every = 1, s_vi_phase, s_vi_count;

void osViSetEvent(OSMesgQueue *mq, OSMesg m, uint32_t retraceCount)
{
    s_vi_mq = mq;
    s_vi_msg = m;
    s_vi_every = retraceCount ? retraceCount : 1;
    s_vi_phase = 0;
}

void nat_vi_retrace(void)
{
    s_vi_count++;
    nat_post_event(OS_EVENT_VI);
    if (s_vi_mq && ++s_vi_phase >= s_vi_every) {
        s_vi_phase = 0;
        osSendMesg(s_vi_mq, s_vi_msg, OS_MESG_NOBLOCK);
    }
}

uint32_t nat_vi_count(void) { return s_vi_count; }
uint32_t osGetCount(void) { return s_vi_count * (NAT_COUNT_HZ / NAT_VI_HZ); }
OSTime osGetTime(void) { return (OSTime)s_vi_count * (NAT_COUNT_HZ / NAT_VI_HZ); }

/* ======================================================================== audio interface */
int32_t nat_vi_clock = 48681812;
uint32_t nat_ai_dacrate, nat_ai_bitrate;

/* osAiSetFrequency of the ROM (game/libultra/osAiSetFrequency.c): dacRate = round(clock / frequency) in single precision, the
 * unsigned frequency converted through float; below 0x84 nothing is written and the answer is -1. */
int32_t osAiSetFrequency(uint32_t frequency)
{
    float ff = (float)(int32_t)frequency, q, f;
    uint32_t dac, bit;
    if ((int32_t)frequency < 0) ff = ff + 4294967296.0f;
    q = (float)nat_vi_clock / ff;
    f = q + 0.5f;
    /* the ROM converts with cvt.w under round-to-zero and faults outside the range */
    if (!(f > -2147483649.0f && f < 2147483648.0f)) { fprintf(stderr, "nat_platform: osAiSetFrequency: float->int out of range\n"); abort(); }
    { int32_t w = (int32_t)f; dac = w < 0 ? 0xFFFFFFFFu : (uint32_t)w; }
    if (dac < 0x84) return -1;
    bit = (dac / 66) & 0xFF;
    if ((int32_t)bit > 16) bit = 16;
    nat_ai_dacrate = dac - 1;
    nat_ai_bitrate = bit - 1;
    return nat_vi_clock / (int32_t)dac;
}

/* ======================================================================== controllers and rumble */
static struct { int present, pak, rumble; } s_cont[MAXCONTROLLERS];

void nat_cont_attach(int channel, int present, int pak, int rumble)
{
    if (channel < 0 || channel >= MAXCONTROLLERS) return;
    s_cont[channel].present = present;
    s_cont[channel].pak = pak && !rumble;       /* one device in the slot: a rumble pak or a memory pak */
    s_cont[channel].rumble = rumble;
    if (!present) { s_cont[channel].pak = s_cont[channel].rumble = 0; }
}

int32_t osContInit(OSMesgQueue *mq, uint8_t *bitpattern, OSContStatus *status)
{
    (void)mq;
    uint8_t bits = 0;
    for (int i = 0; i < MAXCONTROLLERS; i++) {
        if (s_cont[i].present) bits |= (uint8_t)(1u << i);
        if (status) {
            status[i].type = s_cont[i].present ? CONT_TYPE_NORMAL : 0;
            status[i].status = (uint8_t)((s_cont[i].pak || s_cont[i].rumble) ? CONT_CARD_ON : 0);
            status[i].errnum = s_cont[i].present ? 0 : CONT_NO_RESPONSE_ERROR;
        }
    }
    if (bitpattern) *bitpattern = bits;
    return 0;
}

static NatRumbleSink s_sink;
static void *s_sink_ud;
static NatRumbleEvent s_rlog[NAT_RUMBLE_LOG];
static int s_rlog_n;
static unsigned s_rlog_total;

void nat_rumble_set_sink(NatRumbleSink fn, void *ud) { s_sink = fn; s_sink_ud = ud; }
void nat_rumble_clear(void) { s_rlog_n = 0; s_rlog_total = 0; }
int nat_rumble_log(NatRumbleEvent *out, int max)
{
    int n = s_rlog_n < max ? s_rlog_n : max;
    for (int i = 0; i < n; i++) out[i] = s_rlog[i];
    return n;
}

int32_t osMotorInit(OSMesgQueue *mq, OSPfs *pfs, int32_t channel)
{
    if (channel < 0 || channel >= MAXCONTROLLERS || !s_cont[channel].present) return PFS_ERR_NOPACK;
    if (s_cont[channel].pak) return PFS_ERR_DEVICE;
    if (!s_cont[channel].rumble) return PFS_ERR_NOPACK;
    pfs->queue = mq;
    pfs->channel = channel;
    pfs->status |= PFS_MOTOR_INITIALIZED;
    return 0;
}

int32_t __osMotorAccess(OSPfs *pfs, int32_t flag)
{
    if (!(pfs->status & PFS_MOTOR_INITIALIZED)) return PFS_ERR_INVALID;
    if (pfs->channel < 0 || pfs->channel >= MAXCONTROLLERS || !s_cont[pfs->channel].rumble) return PFS_ERR_NOPACK;
    NatRumbleEvent ev = { pfs->channel, flag };
    if (s_rlog_n < NAT_RUMBLE_LOG) s_rlog[s_rlog_n++] = ev;
    s_rlog_total++;
    if (s_sink) s_sink(pfs->channel, flag != 0, s_sink_ud);
    return 0;
}

/* ======================================================================== audio task hand-off */
static NatAudioSink s_asink;
static void *s_asink_ud;
static AudioTask s_alog[NAT_AUDIO_LOG];
static int s_alog_n;
static unsigned s_alog_total;

void nat_audio_set_sink(NatAudioSink fn, void *ud) { s_asink = fn; s_asink_ud = ud; }
void nat_audio_task_clear(void) { s_alog_n = 0; s_alog_total = 0; }
unsigned nat_audio_task_total(void) { return s_alog_total; }
int nat_audio_task_log(AudioTask *out, int max)
{
    int n = s_alog_n < max ? s_alog_n : max;
    for (int i = 0; i < n; i++) out[i] = s_alog[i];
    return n;
}

int32_t nat_audio_task_submit(const AudioTask *task)
{
    if (task == NULL || task->blocks == 0 || task->commands == NULL) return 0;
    if (s_alog_n < NAT_AUDIO_LOG) s_alog[s_alog_n++] = *task;
    s_alog_total++;
    if (s_asink) s_asink(task, s_asink_ud);
    return 1;
}

/* ======================================================================== Controller Pak
 * 32 KB, 128 pages of 256 bytes:  page 0 id block, page 1 inode table (128 big-endian u16: next page, 1 = last page of the file,
 * 3 = free), page 2 its backup, pages 3-4 the directory (16 entries of 32 bytes: game code, company code, start page, status,
 * data sum, ext name, game name), pages 5.. the file data (123 pages). */
#define PAK_BYTES (PFS_PAGES * PFS_PAGE_SIZE)
#define PAK_FREE 3u
#define PAK_EOF 1u
#define DIR_ENTRY 32
static uint8_t *s_pak[MAXCONTROLLERS];

static uint16_t rd16(const uint8_t *p) { return (uint16_t)(p[0] << 8 | p[1]); }
static uint32_t rd32(const uint8_t *p) { return (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | p[3]; }
static void wr16(uint8_t *p, uint16_t v) { p[0] = (uint8_t)(v >> 8); p[1] = (uint8_t)v; }
static void wr32(uint8_t *p, uint32_t v) { p[0] = (uint8_t)(v >> 24); p[1] = (uint8_t)(v >> 16); p[2] = (uint8_t)(v >> 8); p[3] = (uint8_t)v; }

static uint8_t *inode(uint8_t *img) { return img + 1 * PFS_PAGE_SIZE; }
static uint8_t *inode_bak(uint8_t *img) { return img + 2 * PFS_PAGE_SIZE; }
static uint8_t *dir(uint8_t *img, int i) { return img + 3 * PFS_PAGE_SIZE + i * DIR_ENTRY; }
static uint16_t inode_get(uint8_t *img, int page) { return rd16(inode(img) + 2 * page); }
static void inode_set(uint8_t *img, int page, uint16_t v) { wr16(inode(img) + 2 * page, v); wr16(inode_bak(img) + 2 * page, v); }
static int dir_used(uint8_t *img, int i) { return dir(img, i)[8] != 0; }

int nat_pak_attach(int channel, int present)
{
    if (channel < 0 || channel >= MAXCONTROLLERS) return -1;
    free(s_pak[channel]);
    s_pak[channel] = NULL;
    if (present) {
        s_pak[channel] = (uint8_t *)calloc(1, PAK_BYTES);
        if (!s_pak[channel]) return -1;
        s_cont[channel].present = 1;
        s_cont[channel].pak = 1;
        s_cont[channel].rumble = 0;
    } else {
        s_cont[channel].pak = 0;
    }
    return 0;
}

const uint8_t *nat_pak_image(int channel) { return channel >= 0 && channel < MAXCONTROLLERS ? s_pak[channel] : NULL; }

int nat_pak_save(int channel, const char *path)
{
    if (!nat_pak_image(channel)) return -1;
    FILE *f = fopen(path, "wb");
    if (!f) return -1;
    size_t n = fwrite(s_pak[channel], 1, PAK_BYTES, f);
    int rc = fclose(f);
    return n == PAK_BYTES && rc == 0 ? 0 : -1;
}

int nat_pak_load(int channel, const char *path)
{
    if (channel < 0 || channel >= MAXCONTROLLERS) return -1;
    FILE *f = fopen(path, "rb");
    if (!f) return -1;
    uint8_t *img = (uint8_t *)malloc(PAK_BYTES);
    if (!img || fread(img, 1, PAK_BYTES, f) != PAK_BYTES) { free(img); fclose(f); return -1; }
    fclose(f);
    free(s_pak[channel]);
    s_pak[channel] = img;
    s_cont[channel].present = 1;
    s_cont[channel].pak = 1;
    s_cont[channel].rumble = 0;
    return 0;
}

static const uint8_t ID_MAGIC[4] = { 'R', 'S', 'H', 'P' };
static int id_valid(const uint8_t *img)
{
    if (memcmp(img, ID_MAGIC, 4) != 0) return 0;
    uint16_t sum = 0;
    for (int i = 0; i < 6; i++) sum = (uint16_t)(sum + img[i]);
    return rd16(img + 6) == sum && rd16(img + 8) == (uint16_t)~sum;
}
static void format_pak(uint8_t *img)
{
    memset(img, 0, PAK_BYTES);
    memcpy(img, ID_MAGIC, 4);
    img[4] = 1;                                     /* version */
    img[5] = 1;                                     /* banks */
    uint16_t sum = 0;
    for (int i = 0; i < 6; i++) sum = (uint16_t)(sum + img[i]);
    wr16(img + 6, sum);
    wr16(img + 8, (uint16_t)~sum);
    for (int p = PFS_FIRST_DATA_PAGE; p < PFS_PAGES; p++) inode_set(img, p, PAK_FREE);
}

static uint8_t *pak_of(OSPfs *pfs)
{
    if (!pfs || pfs->channel < 0 || pfs->channel >= MAXCONTROLLERS) return NULL;
    return s_pak[pfs->channel];
}

int32_t osPfsInitPak(OSMesgQueue *mq, OSPfs *pfs, int32_t channel)
{
    if (channel < 0 || channel >= MAXCONTROLLERS || !s_cont[channel].present || !s_pak[channel]) return PFS_ERR_NOPACK;
    uint8_t *img = s_pak[channel];
    int fresh = 1;
    for (int i = 0; i < PAK_BYTES; i++) if (img[i]) { fresh = 0; break; }
    pfs->queue = mq;
    pfs->channel = channel;
    pfs->status = 0;
    if (fresh) format_pak(img);                     /* a new pak is formatted on first use */
    if (!id_valid(img)) { pfs->status |= PFS_ID_BROKEN; return PFS_ERR_INCONSISTENT; }
    memcpy(pfs->id, img, 32);
    memset(pfs->label, 0, sizeof pfs->label);
    pfs->version = img[4];
    pfs->banks = img[5];
    pfs->activebank = 0;
    pfs->inode_table = 1;
    pfs->minode_table = 2;
    pfs->dir_table = 3;
    pfs->dir_size = 2;
    pfs->inode_start_page = PFS_FIRST_DATA_PAGE;
    pfs->status |= PFS_INITIALIZED;
    return 0;
}

int32_t osPfsRepairId(OSPfs *pfs)
{
    uint8_t *img = pak_of(pfs);
    if (!img) return PFS_ERR_NOPACK;
    if (!id_valid(img)) {
        uint8_t keep[PAK_BYTES - PFS_PAGE_SIZE];
        memcpy(keep, img + PFS_PAGE_SIZE, sizeof keep);
        format_pak(img);
        memcpy(img + PFS_PAGE_SIZE, keep, sizeof keep);
    }
    pfs->status &= ~PFS_ID_BROKEN;
    memcpy(pfs->id, img, 32);
    pfs->status |= PFS_INITIALIZED;
    return 0;
}

static int32_t check(OSPfs *pfs, uint8_t **img)
{
    *img = pak_of(pfs);
    if (!*img) return PFS_ERR_NOPACK;
    if (!(pfs->status & PFS_INITIALIZED)) return PFS_ERR_INVALID;
    return 0;
}

static int chain_pages(uint8_t *img, int start)
{
    int n = 0;
    for (int p = start; p >= PFS_FIRST_DATA_PAGE && p < PFS_PAGES && n <= PFS_PAGES; ) {
        n++;
        uint16_t nx = inode_get(img, p);
        if (nx == PAK_EOF) return n;
        p = nx;
    }
    return -1;                                      /* broken chain */
}

static int free_pages(uint8_t *img)
{
    int n = 0;
    for (int p = PFS_FIRST_DATA_PAGE; p < PFS_PAGES; p++) if (inode_get(img, p) == PAK_FREE) n++;
    return n;
}

int32_t osPfsFreeBlocks(OSPfs *pfs, int32_t *bytes_not_used)
{
    uint8_t *img;
    int32_t rc = check(pfs, &img);
    if (rc) return rc;
    *bytes_not_used = free_pages(img) * PFS_PAGE_SIZE;
    return 0;
}

int32_t osPfsFileState(OSPfs *pfs, int32_t file_no, OSPfsState *state)
{
    uint8_t *img;
    int32_t rc = check(pfs, &img);
    if (rc) return rc;
    if (file_no < 0 || file_no >= PFS_MAX_FILES || !dir_used(img, file_no)) return PFS_ERR_INVALID;
    const uint8_t *d = dir(img, file_no);
    int pages = chain_pages(img, rd16(d + 6));
    if (pages < 0) return PFS_ERR_INCONSISTENT;
    state->file_size = (uint32_t)pages * PFS_PAGE_SIZE;
    state->game_code = rd32(d);
    state->company_code = rd16(d + 4);
    memcpy(state->ext_name, d + 12, 4);
    memcpy(state->game_name, d + 16, 16);
    return 0;
}

static int find_file(uint8_t *img, uint16_t company, uint32_t game, const uint8_t *game_name, const uint8_t *ext_name)
{
    for (int i = 0; i < PFS_MAX_FILES; i++) {
        const uint8_t *d = dir(img, i);
        if (!d[8]) continue;
        if (rd32(d) != game || rd16(d + 4) != company) continue;
        if (game_name && memcmp(d + 16, game_name, 16) != 0) continue;
        if (ext_name && memcmp(d + 12, ext_name, 4) != 0) continue;
        return i;
    }
    return -1;
}

int32_t osPfsDeleteFile(OSPfs *pfs, uint16_t company_code, uint32_t game_code, uint8_t *game_name, uint8_t *ext_name)
{
    uint8_t *img;
    int32_t rc = check(pfs, &img);
    if (rc) return rc;
    if (company_code == 0 || game_code == 0) return PFS_ERR_INVALID;
    int i = find_file(img, company_code, game_code, game_name, ext_name);
    if (i < 0) return PFS_ERR_INVALID;
    uint8_t *d = dir(img, i);
    for (int p = rd16(d + 6), n = 0; p >= PFS_FIRST_DATA_PAGE && p < PFS_PAGES && n < PFS_PAGES; n++) {
        uint16_t nx = inode_get(img, p);
        inode_set(img, p, PAK_FREE);
        if (nx == PAK_EOF) break;
        p = nx;
    }
    memset(d, 0, DIR_ENTRY);
    return 0;
}

int32_t osPfsAllocateFile(OSPfs *pfs, uint16_t company_code, uint32_t game_code, uint8_t *game_name, uint8_t *ext_name,
                          int32_t nbytes, int32_t *file_no)
{
    uint8_t *img;
    int32_t rc = check(pfs, &img);
    if (rc) return rc;
    if (company_code == 0 || game_code == 0 || nbytes <= 0) return PFS_ERR_INVALID;
    int existing = find_file(img, company_code, game_code, game_name, ext_name);
    if (existing >= 0) { *file_no = existing; return PFS_ERR_EXIST; }
    int64_t need64 = ((int64_t)nbytes + PFS_PAGE_SIZE - 1) / PFS_PAGE_SIZE;       /* 64 bits: a size near INT_MAX must not overflow */
    int need = need64 > PFS_PAGES ? PFS_PAGES : (int)need64;                      /* more than the pak holds is DATA_FULL below */
    if (need > free_pages(img)) return PFS_DATA_FULL;
    int slot = -1;
    for (int i = 0; i < PFS_MAX_FILES; i++) if (!dir_used(img, i)) { slot = i; break; }
    if (slot < 0) return PFS_DIR_FULL;
    int first = -1, prev = -1;
    for (int p = PFS_FIRST_DATA_PAGE, left = need; p < PFS_PAGES && left; p++) {
        if (inode_get(img, p) != PAK_FREE) continue;
        if (prev >= 0) inode_set(img, prev, (uint16_t)p); else first = p;
        inode_set(img, p, PAK_EOF);                 /* the last page so far; the next allocated page relinks it */
        memset(img + p * PFS_PAGE_SIZE, 0, PFS_PAGE_SIZE);
        prev = p;
        left--;
    }
    uint8_t *d = dir(img, slot);
    memset(d, 0, DIR_ENTRY);
    wr32(d, game_code);
    wr16(d + 4, company_code);
    wr16(d + 6, (uint16_t)first);
    d[8] = 1;
    if (ext_name) memcpy(d + 12, ext_name, 4);
    if (game_name) memcpy(d + 16, game_name, 16);
    *file_no = slot;
    return 0;
}

int32_t osPfsReadWriteFile(OSPfs *pfs, int32_t file_no, uint8_t flag, int32_t offset, int32_t nbytes, uint8_t *buffer)
{
    uint8_t *img;
    int32_t rc = check(pfs, &img);
    if (rc) return rc;
    if (file_no < 0 || file_no >= PFS_MAX_FILES || !dir_used(img, file_no)) return PFS_ERR_INVALID;
    if (flag != PFS_READ && flag != PFS_WRITE) return PFS_ERR_INVALID;
    if (offset < 0 || nbytes <= 0 || (offset & 31) || (nbytes & 31) || !buffer) return PFS_ERR_INVALID;
    int pages = chain_pages(img, rd16(dir(img, file_no) + 6));
    if (pages < 0) return PFS_ERR_INCONSISTENT;
    if ((int64_t)offset + nbytes > (int64_t)pages * PFS_PAGE_SIZE) return PFS_ERR_INVALID;
    int page = rd16(dir(img, file_no) + 6);
    for (int skip = offset / PFS_PAGE_SIZE; skip > 0; skip--) page = inode_get(img, page);
    int in_page = offset % PFS_PAGE_SIZE;
    while (nbytes > 0) {
        int n = PFS_PAGE_SIZE - in_page;
        if (n > nbytes) n = nbytes;
        if (flag == PFS_WRITE) memcpy(img + page * PFS_PAGE_SIZE + in_page, buffer, (size_t)n);
        else memcpy(buffer, img + page * PFS_PAGE_SIZE + in_page, (size_t)n);
        buffer += n;
        nbytes -= n;
        in_page = 0;
        if (nbytes > 0) page = inode_get(img, page);
    }
    return 0;
}

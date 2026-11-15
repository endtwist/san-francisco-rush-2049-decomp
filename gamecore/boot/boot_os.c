/* gamecore/boot/boot_os.c — the N64 CPU's thread machinery and the RCP/VI/SI
 * hardware, as the host provides them for the game's own boot (docs/072).
 *
 * Threads. Every N64 thread the game creates (osCreateThread) gets a host
 * pthread that runs its entry through pp_call (so the thread body is the
 * game's own code: hand port > merged registry > shim > loud stub). Exactly
 * one runs at a time — a baton (one mutex, one condvar per thread) — and the
 * baton moves only where libultra's __osDispatchThread would run: a blocking
 * osRecvMesg/osSendMesg, osStartThread / osSetThreadPri / osYieldThread /
 * osStopThread / osDestroyThread, a message that wakes a higher-priority
 * thread (libultra preempts at once), or a hardware event delivered to a
 * waiting higher-priority thread. Priorities and FIFO order among equals are
 * libultra's (__osEnqueueThread inserts after equal priorities). So the game
 * runs deterministically with the N64's scheduling semantics.
 *
 * Each thread keeps its own runtime state (shadow stack pointer pp_sp and the
 * frame bookkeeping of pp_rt.h); the shadow stacks are slices of the 256 KB
 * scratch region (not the ROM thread stacks: hand-port frames may be larger
 * than the ROM's).
 *
 * Mirror state kept ROM-visible: OSThread fields priority (+4), state (+0x10,
 * 1 stopped 2 runnable 4 running 8 waiting), id (+0x14), context pc/sp/a0
 * (written by the exact osCreateThread port), __osRunningThread 0x8002C3E0,
 * __osActiveQueue 0x8002C3DC. Message queues are the ROM layout on the mirror
 * (shims/pp_shim_mq_*); WAITERS are kept host-side (the ROM links the thread
 * into mq->mtqueue/fullqueue; here those lists stay empty) — documented
 * divergence, invisible to game code (only libultra reads those lists).
 *
 * Hardware time. The CPU is infinitely fast: hardware time passes only when
 * every thread is waiting (the idle thread runs) or a thread busy-waits
 * (boot_os_spin). Then the next hardware event is delivered, in this order:
 *   1. completion of a started RSP task (SP interrupt; a gfx task's RDP part
 *      completes right after: DP interrupt)
 *   2. SI (controller read finished)
 *   3. the next of: COUNT == COMPARE (timer), the end of the AI buffer playing
 *      (AI interrupt, OS_EVENT_AI), the VI retrace (1/60 s: CPU count +=
 *      781250, 46.875 MHz / 60)
 * COUNT does not start at 0 with the game: the PIF / IPL3 boot ran before
 * 0x80000400, so field 0 starts at COUNT = BOOT_COUNT0 (boot.h, docs/115).
 * osGetTime counts from there, which decides whether osContInit waits for
 * its 500 ms power-on deadline (it does, here and on the N64, until ~field 22).
 * Events go through __osEventStateTab on the mirror exactly like the N64
 * exception handler (shims pp_shim_post_event).
 */
#define _XOPEN_SOURCE 700
#include "boot.h"
#include "shims/pp_shims.h"
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define RET0 PPRet r; memset(&r, 0, sizeof r)

/* ---- ROM addresses (lui/addiu pairs in the libultra code quoted per use) -- */
#define A_RUNQUEUE      0x8002C3D8u   /* __osRunQueue           (osStartThread 0x800070C0) */
#define A_ACTIVEQUEUE   0x8002C3DCu   /* __osActiveQueue        (osCreateThread 0x8000703C) */
#define A_RUNNING       0x8002C3E0u   /* __osRunningThread      (osStartThread 0x8000715C) */
#define A_VICURR        0x8002C460u   /* __osViCurr             (__osGetActiveQueue 0x8000C660) */
#define A_VINEXT        0x8002C464u   /* __osViNext             (osViSetEvent 0x80006EE8) */
#define A_CURTIME       0x80037C50u   /* __osCurrentTime (u64)  (osGetTime 0x800073E4) */
#define A_BASECOUNT     0x80037C58u   /* __osBaseCounter        (osGetTime 0x800073D0) */
#define A_VIINTRCOUNT   0x80037C5Cu   /* __osViIntrCount        (viMgrMain 0x80006C18) */
#define A_VIRETRACE     0x80036700u   /* viMgrMain retrace countdown (u16) */
#define A_TASKTEMP      0x80036790u   /* osSpTaskLoad's physical copy of the OSTask */

BootStats boot_stats;

/* ---- threads -------------------------------------------------------------- */
enum { T_STOPPED = 1, T_RUNNABLE = 2, T_RUNNING = 4, T_WAITING = 8, T_DEAD = 0x10 };
#define MAXT 16                       /* the ROM creates 13 (with the MusyX pair) */
#define STACK_SLICE 0x3C00u            /* 15 KB per thread in the 256 KB scratch; the
                                          * bottom 8 KB is the power-on context's.
                                          * boot_os_stack_high_water() reports the
                                          * deepest use (the runner prints it) */

typedef struct BootThread {
    u32 addr, entry, arg;
    int id, pri, state;
    unsigned long seq;                 /* FIFO among equal priorities */
    pthread_t th; pthread_cond_t cv; int host_started;
    u32 stack_top;
    /* saved runtime globals */
    u32 sp, ftop, from, entry_sp; const PPPortInfo *port;
    /* wait */
    u32 wait_q; int wait_send;         /* waiting on queue: 0 recv (empty), 1 send (full) */
} BootThread;

static BootThread g_t[MAXT];
static int g_nt;
static BootThread *g_cur;              /* holds the baton */
static unsigned long g_seq;
static pthread_mutex_t g_mx = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t g_done_cv = PTHREAD_COND_INITIALIZER;
static int g_stop, g_stopped_rc;
static const BootConfig *g_cfg;
static u32 g_field;                    /* VI retraces since power-on */
static u64 g_count = BOOT_COUNT0;      /* CPU count register (46.875 MHz); field k starts at
                                        * BOOT_COUNT0 + k * 781250 (boot.h, docs/115) */

/* pending hardware completions */
static u32 g_sp_task, g_sp_type;       /* started task (OSTask address), 0 none */
static int g_sp_pending, g_dp_pending, g_si_pending;
static u32 g_compare;                  /* COP0 Compare (__osSetCompare) */
static int g_compare_armed;
/* AI (docs/072 sec. 8, the audio lane's proposal docs/063 sec. 11.4): the AI's
 * two-entry DMA FIFO. A queued buffer plays len / 4 stereo frames at
 * osViClock / (AI_DACRATE + 1) frames per second (AI_DACRATE as
 * osAiSetFrequency 0x8000BF00 programmed it: gc_ai_dacrate, audio lane); when
 * the playing buffer ends the next queued one starts and the AI interrupt is
 * raised (OS_EVENT_AI 6, the event the AI thread 0x80010A40 waits for). The
 * FIFO full flag is what __osAiDeviceBusy 0x8000FB60 reads (AI_STATUS bit 31):
 * osAiSetNextBuffer returns -1 then and writes nothing. */
extern u32 gc_ai_dacrate;
static u32 g_ai_len[2];
static int g_ai_n;                     /* buffers in the FIFO (0 idle, 2 full) */
static u64 g_ai_end;                   /* COUNT at which the playing buffer ends */
/* tools/sbs (side by side with the emulator) replaces the play time of a buffer with the
 * emulator's own AI timing model (docs/089 sec. 3); NULL in every other run */
u64 (*boot_os_ai_len_hook)(u32 len, u64 now, u64 dflt);
static u64 ai_count_len(u32 len)
{
    u64 clock = (u64)(u32)pp_ld_s32(0x8002C368u);    /* osViClock */
    u64 d = (!clock || !gc_ai_dacrate) ? 781250u     /* no rate programmed yet: one field */
          : (u64)(len / 4u) * 46875000ull * ((u64)gc_ai_dacrate + 1u) / clock;
    return boot_os_ai_len_hook ? boot_os_ai_len_hook(len, g_count, d) : d;
}

static const char *tname(const BootThread *t)
{
    static char b[8][48]; static int k;
    char *s = b[k++ & 7];
    if (!t) return "boot";
    snprintf(s, 48, "T%d@%08X(pri %d)", t->id, t->addr, t->pri);
    return s;
}
const char *boot_os_current_name(void) { return tname(g_cur); }
void boot_os_dump(FILE *f)
{
    static const char *sn[] = { "?", "stopped", "runnable", "?", "running", "?", "?", "?", "waiting" };
    for (int i = 0; i < g_nt; i++) {
        BootThread *t = &g_t[i];
        fprintf(f, "THREAD %s entry=0x%08X state=%s", tname(t), t->entry, t->state == T_DEAD ? "dead" : t->state <= 8 ? sn[t->state] : "?");
        if (t->state == T_WAITING) fprintf(f, " on mq 0x%08X (%s)", t->wait_q, t->wait_send ? "send, full" : "recv, empty");
        fprintf(f, "\n");
    }
}
u32 boot_os_field(void) { return g_field; }
int boot_os_thread_count(void) { return g_nt; }

/* deepest shadow-stack use of any thread so far (bytes): the scratch starts
 * zeroed, so the lowest non-zero byte of a slice is its high-water mark */
u32 boot_os_stack_high_water(void)
{
    u32 worst = 0;
    for (int i = 0; i < g_nt; i++) {
        u32 top = g_t[i].stack_top, lo = top - STACK_SLICE, a = lo;
        while (a < top && pp_ld_u8(a) == 0) a++;
        if (top - a > worst) worst = top - a;
    }
    return worst;
}
u32 boot_os_stack_slice(void) { return STACK_SLICE; }

static BootThread *find_thread(u32 addr)
{
    for (int i = 0; i < g_nt; i++) if (g_t[i].addr == addr) return &g_t[i];
    return NULL;
}

static void save_rt(BootThread *t)
{
    if (!t) return;
    t->sp = pp_sp; t->ftop = pp_frame_top; t->from = pp_frame_rom_sp;
    t->port = pp_cur_port; t->entry_sp = pp_cur_entry_sp;
}
static void load_rt(BootThread *t)
{
    pp_sp = t->sp; pp_frame_top = t->ftop; pp_frame_rom_sp = t->from;
    pp_cur_port = t->port; pp_cur_entry_sp = t->entry_sp;
}

static void mirror_state(BootThread *t, int st)
{
    t->state = st;
    if (st != T_DEAD && t->addr) pp_st_u16(t->addr + 0x10, (u16)st);
}

static BootThread *highest_runnable(void)
{
    BootThread *b = NULL;
    for (int i = 0; i < g_nt; i++) {
        BootThread *t = &g_t[i];
        if (t->state != T_RUNNABLE) continue;
        if (!b || t->pri > b->pri || (t->pri == b->pri && t->seq < b->seq)) b = t;
    }
    return b;
}

static void *host_thread_main(void *p);

/* hand the baton to `next` (already RUNNABLE or chosen); the caller has put
 * itself into its new state. Returns when the caller holds the baton again
 * (never for a dead caller). */
static void switch_to(BootThread *next)
{
    BootThread *me = g_cur;
    if (next == me) { mirror_state(me, T_RUNNING); return; }
    save_rt(me);
    g_cur = next;
    mirror_state(next, T_RUNNING);
    if (next->addr) pp_st_u32(A_RUNNING, next->addr);
    if (g_cfg && g_cfg->verbose)
        fprintf(stderr, "[boot] field %u: %s -> %s\n", g_field, tname(me), tname(next));
    if (!next->host_started) {
        next->host_started = 1;
        pthread_attr_t at; pthread_attr_init(&at);
        pthread_attr_setstacksize(&at, 8u << 20);
        if (pthread_create(&next->th, &at, host_thread_main, next) != 0) gc_fatal("boot: pthread_create");
        pthread_attr_destroy(&at);
    } else {
        pthread_cond_signal(&next->cv);
    }
    if (!me) return;                   /* the power-on context never resumes */
    if (me->state == T_DEAD) return;
    while (g_cur != me) pthread_cond_wait(&me->cv, &g_mx);
    load_rt(me);
}

/* the caller (running) yields to a higher-priority runnable thread if any
 * (libultra: osStartThread / osSetThreadPri / a send that wakes a waiter) */
static void preempt_check(void)
{
    BootThread *h = highest_runnable();
    if (h && g_cur && h->pri > g_cur->pri) {
        g_cur->seq = ++g_seq;
        mirror_state(g_cur, T_RUNNABLE);
        switch_to(h);
    }
}

/* the caller stops running (waiting / stopped / dead): run the best other.
 * This is the host's __osPopThread 0x8000D10C (libultra pops the head of the
 * priority-ordered __osRunQueue for __osDispatchThread): highest_runnable()
 * picks the same thread (highest priority, FIFO among equals). Taking a thread
 * out of the runnable set (k_stop_thread, osDestroyThread, a blocking
 * osRecvMesg / osSendMesg) is the host's __osDequeueThread 0x8000C050 (decomp
 * name dll_remove): the state word leaves T_RUNNABLE, no ROM queue is walked. */
static void reschedule(void)
{
    BootThread *h = highest_runnable();
    if (!h) gc_fatal("boot: no runnable thread (the idle thread is gone?)");
    switch_to(h);
}

static void *host_thread_main(void *p)
{
    BootThread *t = (BootThread *)p;
    pthread_mutex_lock(&g_mx);
    while (g_cur != t) pthread_cond_wait(&t->cv, &g_mx);
    pp_sp = t->stack_top; pp_frame_top = 0; pp_frame_rom_sp = 0; pp_cur_port = NULL; pp_cur_entry_sp = 0;
    PPArg a = pp_ai(t->arg);
    pp_call(t->entry, "i", "thread entry", 1, &a);
    /* a thread function that returns: libultra's __osCleanupThread -> osDestroyThread(NULL) */
    fprintf(stderr, "[boot] %s: entry 0x%08X returned (thread destroyed)\n", tname(t), t->entry);
    mirror_state(t, T_DEAD);
    reschedule();
    pthread_mutex_unlock(&g_mx);
    return NULL;
}

/* ---- message queues with blocking --------------------------------------- */
#define MQ_VALID 0x08u
#define MQ_COUNT 0x10u

/* wake the first (highest priority, FIFO) thread waiting on mq for `send` */
static int wake_one(u32 mq, int send)
{
    BootThread *b = NULL;
    for (int i = 0; i < g_nt; i++) {
        BootThread *t = &g_t[i];
        if (t->state == T_WAITING && t->wait_q == mq && t->wait_send == send)
            if (!b || t->pri > b->pri || (t->pri == b->pri && t->seq < b->seq)) b = t;
    }
    if (!b) return 0;
    b->wait_q = 0; b->seq = ++g_seq;
    mirror_state(b, T_RUNNABLE);
    return 1;
}

static void wait_on(u32 mq, int send)
{
    g_cur->wait_q = mq; g_cur->wait_send = send; g_cur->seq = ++g_seq;
    mirror_state(g_cur, T_WAITING);
    reschedule();
}

static s32 k_recv(u32 mq, u32 msgp, s32 flag)
{
    while (pp_ld_s32(mq + MQ_VALID) == 0) {
        if (flag == 0) return -1;
        wait_on(mq, 0);
    }
    pp_shim_mq_recv(mq, msgp, 0);
    if (wake_one(mq, 1)) preempt_check();
    return 0;
}

static s32 k_send(u32 mq, u32 msg, s32 flag, int jam)
{
    while (!(pp_ld_s32(mq + MQ_VALID) < pp_ld_s32(mq + MQ_COUNT))) {
        if (flag == 0) return -1;
        wait_on(mq, 1);
    }
    if (jam) pp_shim_mq_jam(mq, msg, 0); else pp_shim_mq_send(mq, msg, 0);
    if (wake_one(mq, 0) && g_cur) preempt_check();
    return 0;
}

/* event delivery (the N64 exception handler's send_mesg 0x8000CEDC):
 * __osEventStateTab[e] = { queue, msg }; non-blocking send */
static void post_event(u32 e)
{
    u32 ent = PPS_osEventStateTab + e * 8u;
    u32 mq = pp_ld_u32(ent);
    if (!mq) return;
    if (pp_ld_s32(mq + MQ_VALID) < pp_ld_s32(mq + MQ_COUNT)) {
        pp_shim_mq_send(mq, pp_ld_u32(ent + 4), 0);
        wake_one(mq, 0);
    }
}

/* ---- hardware time --------------------------------------------------------- */
static void vi_retrace(void);

/* deliver the next hardware event; called with the baton held by the idle
 * thread or a spinning thread. Afterwards a woken higher-priority thread runs. */
static void hw_step(void)
{
    if (g_sp_pending) {
        g_sp_pending = 0;
        if (g_sp_type == 1) g_dp_pending = 1;
        post_event(4 /* OS_EVENT_SP */);
    } else if (g_dp_pending) {
        g_dp_pending = 0;
        post_event(9 /* OS_EVENT_DP */);
    } else if (g_si_pending) {
        g_si_pending = 0;
        post_event(5 /* OS_EVENT_SI */);
    } else {
        /* the next of: COUNT reaches COMPARE (timer interrupt), VI retrace */
        u64 next_vi = BOOT_COUNT0 + (u64)(g_field + 1) * 781250u;
        u32 to_cmp = g_compare - (u32)g_count;
        if (g_ai_n && g_ai_end <= next_vi && (!g_compare_armed || to_cmp == 0 || g_ai_end <= g_count + to_cmp)) {
            if (g_ai_end > g_count) g_count = g_ai_end;
            g_ai_len[0] = g_ai_len[1];
            g_ai_n--;
            g_ai_end = g_ai_n ? g_count + ai_count_len(g_ai_len[0]) : 0;
            boot_stats.ai_events++;
            post_event(6 /* OS_EVENT_AI */);
        } else if (g_compare_armed && to_cmp != 0 && g_count + to_cmp <= next_vi) {
            g_count += to_cmp;
            g_compare_armed = 0;
            post_event(3 /* OS_EVENT_COUNTER */);
        } else {
            vi_retrace();
        }
    }
    if (g_stop) {
        /* park the machine: wake boot_run; this thread keeps the baton forever */
        pthread_cond_broadcast(&g_done_cv);
        for (;;) pthread_cond_wait(&g_cur->cv, &g_mx);
    }
    preempt_check();
}

void boot_os_spin(void) { hw_step(); }

/* the next hardware event, unless it is the VI retrace (returns 0 then and does
 * nothing): RSP / RDP / SI completions, an AI buffer end or the timer inside
 * the current field. tools/sbs uses it to let in-field hardware time pass
 * without starting a new field (docs/089 sec. 2). */
int boot_os_spin_in_field(void)
{
    if (!g_sp_pending && !g_dp_pending && !g_si_pending) {
        u64 next_vi = BOOT_COUNT0 + (u64)(g_field + 1) * 781250u;
        u32 to_cmp = g_compare - (u32)g_count;
        int ai = g_ai_n && g_ai_end <= next_vi;
        int cmp = g_compare_armed && to_cmp != 0 && g_count + to_cmp <= next_vi;
        if (!ai && !cmp) return 0;
    }
    hw_step();
    return 1;
}


void boot_os_idle(void)
{
    for (;;) hw_step();
}

/* ---- VI: hardware retrace + the VI manager's work ------------------------- */
/* The VI manager thread (viMgrMain 0x80006BB0, pri 254) is a ROM thread; its
 * body is ported (boot_vimgr, below) and woken through the VI event like on
 * the N64. The VI hardware side of __osViSwapContext (registers) is the
 * present hook. */
static void vi_retrace(void)
{
    g_field++;
    g_count = BOOT_COUNT0 + (u64)g_field * 781250u;
    post_event(7 /* OS_EVENT_VI */);
    if (g_cfg && g_cfg->hooks.retrace && g_cfg->hooks.retrace(g_cfg->hooks.user, g_field)) g_stop = 1;
}

/* __osViSwapContext 0x8000C670, mirror part: the hardware registers it
 * programs from __osViNext (framebuffer origin, mode) are the present hook;
 * then __osViCurr <-> __osViNext and *next = *curr (0x30 bytes). */
static void vi_swap_context(void)
{
    u32 next = pp_ld_u32(A_VINEXT);
    u32 fb = pp_ld_u32(next + 4), mode = pp_ld_u32(next + 8);
    if (g_cfg && g_cfg->hooks.present && fb) g_cfg->hooks.present(g_cfg->hooks.user, fb, mode);
    /* the ROM clears the swap-pending flag bits as it programs the registers:
     * state &= ~(0x10|...)? -- __osViSwapContext keeps state; viMgr copies */
    u32 curr = pp_ld_u32(A_VICURR);
    pp_st_u32(A_VICURR, next);
    pp_st_u32(A_VINEXT, curr);
    pp_copy(curr, next, 0x30);
    boot_stats.swaps++;
}

/* viMgrMain 0x80006BB0 (thread body, arg = __osViDevMgr 0x8002C330) */
static void boot_vimgr(u32 mgr)
{
    u32 v = pp_ld_u32(A_VICURR);
    u16 rc = pp_ld_u16(v + 2);
    pp_st_u16(A_VIRETRACE, rc);
    if (rc == 0) pp_st_u16(A_VIRETRACE, 1);
    for (;;) {
        PP_FRAME(fp, 0x50);
        u32 msgp = fp + 0x44;
        pp_st_u32(msgp, 0);
        k_recv(pp_ld_u32(mgr + 0xC), msgp, 1);
        u16 type = pp_ld_u16(pp_ld_u32(msgp));
        if (type == 13) {                         /* VI */
            vi_swap_context();
            u16 c = (u16)(pp_ld_u16(A_VIRETRACE) - 1);
            pp_st_u16(A_VIRETRACE, c);
            if (c == 0) {
                u32 q = pp_ld_u32(A_VICURR);
                if (pp_ld_u32(q + 0x10) != 0) k_send(pp_ld_u32(q + 0x10), pp_ld_u32(q + 0x14), 0, 0);
                pp_st_u16(A_VIRETRACE, pp_ld_u16(q + 2));
            }
            pp_st_u32(A_VIINTRCOUNT, pp_ld_u32(A_VIINTRCOUNT) + 1);
            u32 cnt = (u32)g_count, base = pp_ld_u32(A_BASECOUNT);
            u64 t = pp_ld_u64(A_CURTIME) + (u32)(cnt - base);
            pp_st_u32(A_BASECOUNT, cnt);
            pp_st_u64(A_CURTIME, t);
        } else if (type == 14) {                  /* COUNTER */
            pp_call(0x8000C11Cu, "", "__osTimerInterrupt", 0, NULL);
        }
    }
}

/* ---- libultra entry points (hand entries) ---------------------------------- */
/* osCreateThread 0x80006F30 (t, id, entry, arg, sp, pri): the ROM's stores,
 * then the host thread record. */
static void k_create_thread(u32 t, s32 id, u32 entry, u32 arg, u32 sp, s32 pri)
{
    pp_st_s32(t + 0x14, id);
    pp_st_s32(t + 0x04, pri);
    pp_st_u32(t + 0x00, 0);
    pp_st_u32(t + 0x08, 0);
    pp_st_u32(t + 0x11C, entry);
    pp_st_s32(t + 0x38, (s32)arg >> 31); pp_st_u32(t + 0x3C, arg);
    pp_st_s32(t + 0xF0, ((s32)sp >> 31) - (s32)(sp < 16u));
    pp_st_u32(t + 0xF4, sp - 16);
    pp_st_s32(t + 0x100, -1); pp_st_u32(t + 0x104, 0x8000D298u);   /* ra = __osCleanupThread */
    pp_st_u32(t + 0x118, 0xFF03u);
    pp_st_u32(t + 0x128, (0x003FFF01u & 0x003F0000u) >> 16);
    pp_st_u32(t + 0x12C, 0x01000800u);
    pp_st_u32(t + 0x18, 0);
    pp_st_u16(t + 0x10, 1);
    pp_st_u16(t + 0x12, 0);
    pp_st_u32(t + 0x0C, pp_ld_u32(A_ACTIVEQUEUE));
    pp_st_u32(A_ACTIVEQUEUE, t);
    BootThread *b = find_thread(t);
    if (!b) {
        if (g_nt >= MAXT) gc_fatal("boot: too many threads");
        b = &g_t[g_nt];
        memset(b, 0, sizeof *b);
        pthread_cond_init(&b->cv, NULL);
        b->stack_top = PP_STACK_TOP - (u32)g_nt * STACK_SLICE;
        g_nt++;
        if (PP_STACK_TOP - (u32)g_nt * STACK_SLICE < 0x80802000u) gc_fatal("boot: shadow stack slices exhausted");
    } else if (b->host_started && b->state != T_DEAD) {
        gc_fatal("boot: osCreateThread on live thread 0x%08X", t);
    }
    b->addr = t; b->id = id; b->entry = entry; b->arg = arg; b->pri = pri; b->state = T_STOPPED;
    b->host_started = 0;
    if (g_cfg && g_cfg->verbose)
        fprintf(stderr, "[boot] osCreateThread %s entry 0x%08X arg 0x%08X\n", tname(b), entry, arg);
}

static void k_start_thread(u32 t)
{
    BootThread *b = find_thread(t);
    if (!b) gc_fatal("boot: osStartThread on unknown thread 0x%08X", t);
    if (b->state == T_STOPPED) {
        b->seq = ++g_seq;
        mirror_state(b, T_RUNNABLE);
    }
    if (!g_cur) { reschedule(); return; }  /* boot context: dispatch, never return */
    preempt_check();
}

static void k_set_pri_x(u32 t, s32 pri, int mirror)
{
    BootThread *b = t ? find_thread(t) : g_cur;
    if (!b) gc_fatal("boot: osSetThreadPri on unknown thread 0x%08X", t);
    if (b->pri == pri) return;
    b->pri = pri;
    if (mirror) pp_st_s32(b->addr + 4, pri);
    if (b == g_cur) {
        BootThread *h = highest_runnable();
        if (h && h->pri > pri) { b->seq = ++g_seq; mirror_state(b, T_RUNNABLE); switch_to(h); }
    } else {
        preempt_check();
    }
}

static void k_set_pri(u32 t, s32 pri) { k_set_pri_x(t, pri, 1); }
/* tools/sbs: the scheduling priority of thread t (0: the running one) changes host-side only (the OSThread
 * priority word in RDRAM keeps the game's value, also while another thread runs; docs/089 sec. 2) */
void boot_os_set_host_pri(u32 t, s32 pri) { k_set_pri_x(t, pri, 0); }

static void k_stop_thread(u32 t)
{
    BootThread *b = t ? find_thread(t) : g_cur;
    if (!b) return;
    if (b == g_cur) { mirror_state(b, T_STOPPED); reschedule(); return; }
    if (b->state == T_RUNNABLE || b->state == T_WAITING) { b->wait_q = 0; mirror_state(b, T_STOPPED); }
}

static void k_yield(void)
{
    BootThread *h = highest_runnable();
    if (h && h->pri >= g_cur->pri) { g_cur->seq = ++g_seq; mirror_state(g_cur, T_RUNNABLE); switch_to(h); }
}

/* ---- RCP tasks ------------------------------------------------------------- */
/* osSpTaskLoad 0x8000794C, mirror part: _VirtualToPhysicalTask copies the
 * OSTask (0x40) to 0x80036790 and converts its non-NULL pointers
 * (+0x10,+0x18,+0x20,+0x28,+0x2C,+0x30,+0x38) to physical; a yielded task
 * resumes from its yield buffer. The DMEM/IMEM DMA is the RSP's (hook).
 * The conversion is osVirtualToPhysical's (pp_shim_osVirtualToPhysical): KSEG0 /
 * KSEG1 mask off, anything else would go to the TLB probe __osProbeTLB
 * 0x8000FCB0, which the host answers as the N64 does when no TLB entry is
 * mapped (the game maps none): -1, loudly. */
static void k_sp_task_load(u32 task)
{
    pp_copy(A_TASKTEMP, task, 0x40);
    static const u32 offs[] = { 0x10, 0x18, 0x20, 0x28, 0x2C, 0x30, 0x38 };
    for (unsigned i = 0; i < sizeof offs / sizeof offs[0]; i++) {
        u32 a = pp_ld_u32(A_TASKTEMP + offs[i]);
        if (a) pp_st_u32(A_TASKTEMP + offs[i], pp_shim_osVirtualToPhysical(a));
    }
    if (pp_ld_u32(A_TASKTEMP + 4) & 1) {
        pp_st_u32(A_TASKTEMP + 0x18, pp_ld_u32(A_TASKTEMP + 0x38));
        pp_st_u32(A_TASKTEMP + 0x1C, pp_ld_u32(A_TASKTEMP + 0x3C));
        pp_st_u32(task + 4, pp_ld_u32(task + 4) & ~1u);
        if (pp_ld_u32(A_TASKTEMP + 4) & 4)
            pp_st_u32(A_TASKTEMP + 0x10, pp_ld_u32(((pp_ld_u32(task + 0x38) + 0xBFC) | 0xA0000000u)));
    }
    g_sp_task = task;
}

static void k_sp_task_start(u32 task)
{
    u32 type = pp_ld_u32(task + 0);
    if (type == 1) boot_stats.gfx_tasks++; else if (type == 2) boot_stats.audio_tasks++;
    if (g_cfg && g_cfg->hooks.sp_task) g_cfg->hooks.sp_task(g_cfg->hooks.user, task, type);
    g_sp_type = type;
    g_sp_pending = 1;
}

/* ---- SI: the PIF (controllers) ------------------------------------------ */
/* __osSiRawStartDma 0x8000E4B0 (dir, buf): 64 bytes RDRAM <-> PIF RAM; the
 * SI interrupt follows (hardware event). OS_WRITE (1): the command block
 * goes to the PIF. OS_READ (0): the PIF runs the joybus commands and the
 * block with the responses comes back. Never busy -> 0.
 * Joybus (the PIF's own protocol, per channel, from byte 0): 0x00 skip
 * channel, 0xFF padding, 0xFE end, else tx = b & 0x3F, rx = next & 0x3F,
 * tx command bytes, rx response bytes. Commands: 0x00 / 0xFF status ->
 * {0x05, 0x00, pak}: a standard controller, pak 0x02 = no Controller Pak
 * (as every captured menu dump: dumps/m64ctl a1/c1, status words 00050200),
 * 0x01 = an accessory inserted (boot_pak_status, docs/111);
 * 0x01 read -> {buttons hi, lo, stick x, y}; 0x02 / 0x03 accessory read /
 * write -> the accessory in that controller (boot_pak.c: Controller Pak or
 * Rumble Pak). No device (or no accessory for 0x02 / 0x03): rx byte |= 0x80.
 * The control byte (63) is cleared once the PIF ran the block. */
static u8 g_pif[64];

static void pif_run(void)
{
    int ch = 0;
    for (int i = 0; i < 63 && ch < 6;) {
        u8 b = g_pif[i];
        if (b == 0xFE) break;
        if (b == 0xFF) { i++; continue; }
        if (b == 0x00) { ch++; i++; continue; }
        int tx = b & 0x3F, rx = g_pif[i + 1] & 0x3F;
        if (i + 2 + tx + rx > 63) break;
        u8 *cmd = &g_pif[i + 2], *res = &g_pif[i + 2 + tx];
        u16 btn = 0; s8 x = 0, y = 0; int present = ch < 4;
        if (g_cfg && g_cfg->hooks.pad && ch < 4) g_cfg->hooks.pad(g_cfg->hooks.user, ch, &btn, &x, &y, &present);
        if (!present || ch >= 4) {
            g_pif[i + 1] |= 0x80;
        } else if ((cmd[0] == 0x00 || cmd[0] == 0xFF) && rx >= 3) {
            res[0] = 0x05; res[1] = 0x00; res[2] = boot_pak_status(ch);
        } else if (cmd[0] == 0x01 && rx >= 4) {
            res[0] = (u8)(btn >> 8); res[1] = (u8)btn; res[2] = (u8)x; res[3] = (u8)y;
        } else if ((cmd[0] == 0x02 || cmd[0] == 0x03) && boot_pak_joybus(ch, cmd, tx, res, rx)) {
            /* answered by the accessory */
        } else {
            g_pif[i + 1] |= 0x80;   /* a command the controller does not answer */
        }
        i += 2 + tx + rx;
        ch++;
    }
    g_pif[63] = 0;
}

/* the PIF alone, for tools/gate/pak_selftest.c (docs/111): run one 64-byte
 * joybus block in place, as an OS_READ of __osSiRawStartDma does after its write */
void boot_os_pif_exec(u8 *ram64)
{
    memcpy(g_pif, ram64, 64);
    pif_run();
    memcpy(ram64, g_pif, 64);
}

static PPRet t_si_dma(const PPArg *a)
{
    RET0;
    u32 dir = a[0].v.i, buf = a[1].v.i;
    if (dir == 1) {
        for (int i = 0; i < 64; i++) g_pif[i] = pp_ld_u8(buf + (u32)i);
    } else {
        pif_run();
        for (int i = 0; i < 64; i++) pp_st_u8(buf + (u32)i, g_pif[i]);
        boot_stats.si_reads++;
    }
    g_si_pending = 1;
    r.i = 0;
    return r;
}

/* ---- CPU: COUNT / COMPARE, interrupt enable -------------------------------- */
/* __osSetCompare 0x8000FB90: mtc0 a0, Compare (writing Compare also clears
 * a pending timer interrupt) */
static PPRet t_set_compare(const PPArg *a)
{
    RET0; g_compare = a[0].v.i; g_compare_armed = 1;
    if (g_cfg && g_cfg->verbose) fprintf(stderr, "[boot] field %u: Compare = 0x%08X (count 0x%08X)\n", g_field, g_compare, (u32)g_count);
    return r;
}
/* __osDisableInt 0x8000C4B0 / __osRestoreInt 0x8000C520: Status.IE. Hardware
 * events are only delivered when a thread waits or spins (never inside a
 * disable/restore pair), so IE has no further effect; the ROM returns the
 * previous IE bit, which is 1 in thread context. */
static PPRet t_disable_int(const PPArg *a) { RET0; (void)a; r.i = 1; return r; }
static PPRet t_restore_int(const PPArg *a) { RET0; (void)a; return r; }

/* ---- adapters --------------------------------------------------------------- */
#define AI(k) (a[k].v.i)
static PPRet t_create_thread(const PPArg *a)
{
    RET0;
    /* o32: a0..a3 in registers, sp and pri are stack arguments 5 and 6 */
    k_create_thread(AI(0), (s32)AI(1), AI(2), AI(3), AI(4), (s32)AI(5));
    return r;
}
static PPRet t_start_thread(const PPArg *a) { RET0; k_start_thread(AI(0)); return r; }
static PPRet t_set_pri(const PPArg *a) { RET0; k_set_pri(AI(0), (s32)AI(1)); return r; }
static PPRet t_stop_thread(const PPArg *a) { RET0; k_stop_thread(AI(0)); return r; }
static PPRet t_destroy_thread(const PPArg *a)
{
    RET0; BootThread *b = AI(0) ? find_thread(AI(0)) : g_cur;
    if (b) { if (b == g_cur) { mirror_state(b, T_DEAD); reschedule(); } else mirror_state(b, T_DEAD); }
    return r;
}
static PPRet t_yield(const PPArg *a) { RET0; (void)a; k_yield(); return r; }
static PPRet t_recv(const PPArg *a) { RET0; r.i = (u32)k_recv(AI(0), AI(1), (s32)AI(2)); return r; }
static PPRet t_send(const PPArg *a) { RET0; r.i = (u32)k_send(AI(0), AI(1), (s32)AI(2), 0); return r; }
static PPRet t_jam(const PPArg *a) { RET0; r.i = (u32)k_send(AI(0), AI(1), (s32)AI(2), 1); return r; }

/* osViSetEvent 0x80006ED0: next->msgq = mq; next->msg = m; next->retraceCount = n */
static PPRet t_vi_set_event(const PPArg *a)
{
    RET0; u32 n = pp_ld_u32(A_VINEXT);
    pp_st_u32(n + 0x10, AI(0)); pp_st_u32(pp_ld_u32(A_VINEXT) + 0x14, AI(1));
    pp_st_u16(pp_ld_u32(A_VINEXT) + 2, (u16)AI(2));
    return r;
}
/* osViSwapBuffer 0x80007590: next->framep = fb; next->state |= 0x10 */
static PPRet t_vi_swap(const PPArg *a)
{
    RET0; pp_st_u32(pp_ld_u32(A_VINEXT) + 4, AI(0));
    u32 n = pp_ld_u32(A_VINEXT); pp_st_u16(n, (u16)(pp_ld_u16(n) | 0x10));
    return r;
}
static PPRet t_vi_get_cur(const PPArg *a) { RET0; (void)a; r.i = pp_ld_u32(pp_ld_u32(A_VICURR) + 4); return r; }
static PPRet t_vi_get_next(const PPArg *a) { RET0; (void)a; r.i = pp_ld_u32(pp_ld_u32(A_VINEXT) + 4); return r; }
/* osViSetMode 0x80006D40: next->modep = m; next->state = 1; next->control = m->comRegs.ctrl (+4) */
static PPRet t_vi_set_mode(const PPArg *a)
{
    RET0; u32 n = pp_ld_u32(A_VINEXT);
    pp_st_u32(n + 8, AI(0)); pp_st_u16(pp_ld_u32(A_VINEXT), 1);
    n = pp_ld_u32(A_VINEXT); pp_st_u32(n + 0xC, pp_ld_u32(pp_ld_u32(n + 8) + 4));
    return r;
}
/* osViBlack 0x80006DA0 (u8 active): next->state |= 0x20 / &= ~0x20 */
static PPRet t_vi_black(const PPArg *a)
{
    RET0; u32 n = pp_ld_u32(A_VINEXT);
    if ((u8)AI(0)) pp_st_u16(n, (u16)(pp_ld_u16(n) | 0x20)); else pp_st_u16(n, (u16)(pp_ld_u16(n) & 0xFFDF));
    return r;
}

/* __osViInit 0x8000C540 (mirror part; the VI register writes and the wait
 * for the current line < 11 are hardware) */
static void k_vi_init(void)
{
    pp_shim_bzero(0x8002C400u, 0x60);
    pp_st_u32(A_VICURR, 0x8002C400u);
    pp_st_u32(A_VINEXT, 0x8002C430u);
    pp_st_u16(0x8002C430u + 2, 1);
    pp_st_u16(pp_ld_u32(A_VICURR) + 2, 1);
    pp_st_u32(pp_ld_u32(A_VINEXT) + 4, 0x80000000u);
    pp_st_u32(pp_ld_u32(A_VICURR) + 4, 0x80000000u);
    u32 tv = pp_ld_u32(0x80000300u);
    u32 mode = tv == 0 ? 0x8002C4E0u : tv == 2 ? 0x8002C530u : 0x8002C580u;   /* PAL / MPAL / NTSC LAN1 */
    pp_st_u32(pp_ld_u32(A_VINEXT) + 8, mode);
    pp_st_u16(pp_ld_u32(A_VINEXT), 0x20);
    u32 n = pp_ld_u32(A_VINEXT);
    pp_st_u32(n + 0xC, pp_ld_u32(pp_ld_u32(n + 8) + 4));
    vi_swap_context();
}

/* osCreateViManager 0x80006A30(pri) */
static PPRet t_create_vimgr(const PPArg *a)
{
    RET0; s32 pri = (s32)AI(0);
    const u32 mgr = 0x8002C330u;
    if (pp_ld_u32(mgr) != 0) return r;
    /* __osTimerServicesInit 0x8000C090 */
    pp_st_u32(A_CURTIME, 0); pp_st_u32(A_CURTIME + 4, 0);
    pp_st_u32(A_BASECOUNT, 0); pp_st_u32(A_VIINTRCOUNT, 0);
    { u32 tl = pp_ld_u32(0x8002C3F0u);
      pp_st_u32(tl + 4, tl); pp_st_u32(tl, pp_ld_u32(tl + 4));
      pp_st_u32(tl + 0x10, 0); pp_st_u32(tl + 0x14, 0);
      pp_st_u32(tl + 8, 0); pp_st_u32(tl + 0xC, 0);
      pp_st_u32(tl + 0x18, 0); pp_st_u32(tl + 0x1C, 0); }
    pp_st_u32(0x8002C34Cu, 0);
    pp_shim_mq_create(0x800366A0u, 0x800366B8u, 5);
    pp_st_u16(0x800366D0u, 13); pp_st_u8(0x800366D2u, 0); pp_st_u32(0x800366D4u, 0);
    pp_st_u16(0x800366E8u, 14); pp_st_u8(0x800366EAu, 0); pp_st_u32(0x800366ECu, 0);
    PPArg ev[3] = { pp_ai(7), pp_ai(0x800366A0u), pp_ai(0x800366D0u) };
    pp_call(0x80006E10u, "iii", "osSetEventMesg", 3, ev);
    ev[0] = pp_ai(3); ev[2] = pp_ai(0x800366E8u);
    pp_call(0x80006E10u, "iii", "osSetEventMesg", 3, ev);
    s32 oldpri = -1;
    s32 mypri = g_cur ? g_cur->pri : 0;
    if (mypri < pri) { oldpri = mypri; k_set_pri(0, pri); }
    pp_st_u32(mgr + 0, 1);
    pp_st_u32(mgr + 4, 0x800354F0u);
    pp_st_u32(mgr + 8, 0x800366A0u);
    pp_st_u32(mgr + 0xC, 0x800366A0u);
    pp_st_u32(mgr + 0x10, 0); pp_st_u32(mgr + 0x14, 0); pp_st_u32(mgr + 0x18, 0);
    k_create_thread(0x800354F0u, 0, 0x80006BB0u, mgr, 0x800366A0u, pri);
    k_vi_init();
    k_start_thread(0x800354F0u);
    if (oldpri != -1) k_set_pri(0, oldpri);
    return r;
}
static PPRet t_vimgr_main(const PPArg *a) { RET0; boot_vimgr(AI(0)); return r; }

/* osCreatePiManager 0x80008210(pri, cmdQ, cmdBuf, cmdMsgCnt): the PI manager
 * state on the mirror; DMA requests are served synchronously (osPiStartDma
 * below), so the manager thread (__osDevMgrMain) never has work. */
static PPRet t_create_pimgr(const PPArg *a)
{
    RET0;
    const u32 mgr = PPS_osPiMgrState;
    if (pp_ld_u32(mgr) != 0) return r;
    pp_shim_mq_create(AI(1), AI(2), (s32)AI(3));
    pp_shim_mq_create(0x80037A80u, 0x80037A98u, 1);
    if (pp_ld_u32(0x8002C4A0u) == 0) {      /* __osPiCreateAccessQueue 0x8000DBC0 */
        pp_st_u32(0x8002C4A0u, 1);
        pp_shim_mq_create(0x80037AB0u, 0x80037AC8u, 1);
        pp_shim_mq_send(0x80037AB0u, 0, 0);
    }
    PPArg ev[3] = { pp_ai(8), pp_ai(0x80037A80u), pp_ai(0x22222222u) };
    pp_call(0x80006E10u, "iii", "osSetEventMesg", 3, ev);
    pp_st_u32(mgr + 0, 1);
    pp_st_u32(mgr + 4, 0x80037930u);
    pp_st_u32(mgr + 8, AI(1));
    pp_st_u32(mgr + 0xC, 0x80037A80u);
    pp_st_u32(mgr + 0x10, 0x80037AB0u);
    pp_st_u32(mgr + 0x14, 0x8000DCD0u);
    pp_st_u32(mgr + 0x18, 0x8000DDA0u);
    return r;
}

/* osPiStartDma 0x80008630(mb, pri, dir, devAddr, vAddr, n, mq): descriptor
 * as the ROM fills it (shims), the transfer from the resources folder's
 * cartridge image, completion message at once */
static PPRet t_pi_start_dma(const PPArg *a)
{
    RET0;
    u32 mb = AI(0), dir = AI(2), dev = AI(3), v = AI(4), n = AI(5), mq = AI(6);
    if (pp_ld_u32(PPS_osPiMgrState) == 0) { r.i = (u32)-1; return r; }
    pp_st_u16(mb + 0, dir == 0 ? 0xB : 0xC);
    pp_st_u8(mb + 2, (u8)AI(1));
    pp_st_u32(mb + 4, mq); pp_st_u32(mb + 8, v); pp_st_u32(mb + 0xC, dev);
    pp_st_u32(mb + 0x10, n); pp_st_u32(mb + 0x14, 0);
    if (dir == 0) {
        boot_stats.pi_dmas++;
        /* the PI manager's DMA routine 0x8000DDA0 writes PI_CART_ADDR = (handle
         * base 0xB0000000 | devAddr) & 0x1FFFFFFF (0x8000DF08..DF24): the
         * cartridge offset is devAddr & 0x0FFFFFFF for a plain offset and for
         * the KSEG1 address MusyX's sample streaming builds (docs/073 sec. 6);
         * the message keeps the caller's devAddr (mb + 0xC above) */
        int rc = boot_res_pi_read(dev & 0x0FFFFFFFu, v, n);
        if (rc != 0)
            gc_fatal("boot: PI DMA cartridge 0x%06X..0x%06X (devAddr 0x%08X -> 0x%08X, %u bytes): %s (docs/074)",
                     dev & 0x0FFFFFFFu, (dev & 0x0FFFFFFFu) + n, dev, v, n,
                     rc == -3 ? "the range is code (text / ucode), which the resources folder does not ship"
                              : "no resources-manifest entry serves this range");
    }
    k_send(mq, mb, 0, 0);
    return r;
}

/* osPiReadIo 0x800081D0(devAddr, *data) -> __osPiRawReadIo 0x8000DC80:
 * *data = word at (osRomBase | devAddr | 0xA0000000), returns 0. Inside the
 * cartridge image the word comes from the resources folder; past its end
 * (the ROM is 12 MB) the PI bus returns open-bus data, the low 16 bits of
 * the address in both halves. boot_main reads 16 words at 0x00FFB000 (past
 * the end) into a local it never reads. */
static PPRet t_pi_read_io(const PPArg *a)
{
    RET0;
    u32 phys = (pp_ld_u32(0x80000308u) | AI(0) | 0xA0000000u) & 0x1FFFFFFFu, w;
    u32 rom = phys - 0x10000000u;
    if (phys >= 0x10000000u && phys < 0x10C00000u) {
        PP_FRAME(fp, 8);
        if (boot_res_pi_read(rom, fp, 4) != 0)
            gc_fatal("boot: osPiReadIo cartridge 0x%06X..0x%06X: no resources-manifest entry serves it (docs/074)", rom, rom + 4);
        w = pp_ld_u32(fp);
    } else {
        w = (phys & 0xFFFFu) | (phys & 0xFFFFu) << 16;
    }
    pp_st_u32(AI(1), w);
    return r;
}

/* osViSetSpecialFeatures 0x80007D20(func): __osViNext->control (+0xC) bits
 * per request (1/2 gamma on/off 8, 4/8 gamma dither 4, 0x10/0x20 divot 0x10,
 * 0x40 dither filter on: |0x10000 &~0x300, 0x80 off: &~0x10000 | mode
 * comRegs.ctrl & 0x300), then state |= 8 (update). The interrupt mask
 * save/restore around it is CPU state. */
static PPRet t_vi_special(const PPArg *a)
{
    RET0;
    u32 f = AI(0), n = pp_ld_u32(A_VINEXT);
    u32 c = pp_ld_u32(n + 0xC);
    if (f & 1) c |= 8;
    if (f & 2) c &= ~8u;
    if (f & 4) c |= 4;
    if (f & 8) c &= ~4u;
    if (f & 0x10) c |= 0x10;
    if (f & 0x20) c &= ~0x10u;
    if (f & 0x40) { c |= 0x10000u; c &= ~0x300u; }
    pp_st_u32(n + 0xC, c);
    if (f & 0x80) {
        c &= 0xFFFEFFFFu;
        pp_st_u32(n + 0xC, c);
        c |= pp_ld_u32(pp_ld_u32(n + 8) + 4) & 0x300u;
        pp_st_u32(n + 0xC, c);
    }
    pp_st_u16(n, (u16)(pp_ld_u16(n) | 8));
    return r;
}

/* osInitialize 0x80007E80 (mirror part). The COP0/FPU/SP register writes,
 * the PIF handshake and the clock-rate probe are hardware. RDRAM writes:
 * __osFinalrom (0x800367D0) = 1; the exception vectors 0x80000000/80/100/180
 * get the 16-byte __osExceptionPreamble that libultra copies from 0x8000C980
 * as data. That source is code (not shipped, docs/074 sec. 3.2, docs/077 sec. 5),
 * so the host synthesises the same four words: a jump through k0 to the
 * exception handler __osException 0x8000C990 (the word after the preamble):
 *   lui k0, hi(handler); addiu k0, k0, lo(handler); jr k0; nop
 * Nothing on the host executes the vectors; they are written because the ROM
 * writes them (RDRAM state). */
#define EXC_HANDLER 0x8000C990u
static PPRet t_os_initialize(const PPArg *a)
{
    RET0; (void)a;
    pp_st_u32(0x800367D0u, 1);
    u32 hi = (EXC_HANDLER + 0x8000u) >> 16, lo = EXC_HANDLER & 0xFFFFu;   /* addiu sign-extends lo */
    const u32 pre[4] = {
        0x3C000000u | (26u << 16) | hi,              /* lui   k0, hi       (0x3C1A8001) */
        0x24000000u | (26u << 21) | (26u << 16) | lo,/* addiu k0, k0, lo   (0x275AC990) */
        (26u << 21) | 0x08u,                         /* jr    k0           (0x03400008) */
        0u                                           /* nop */
    };
    for (u32 v = 0x80000000u; v <= 0x80000180u; v += 0x80)
        for (u32 i = 0; i < 4; i++) pp_st_u32(v + 4 * i, pre[i]);
    /* the ROM's mirror stores after the TLB / FPU set-up (0x80008018..0x800080D0; found by the sbs
     * side-by-side comparison, docs/081 D1): osClockRate (u64 0x8002C360) = osClockRate * 3 / 4
     * (__ll_mul then __ull_div); osResetType (0x8000030C) == 0 -> bzero osAppNMIBuffer 0x8000031C (64);
     * osViClock (0x8002C368) by osTvType (0x80000300): PAL 0 -> 0x02F5B2D2, MPAL 2 -> 0x02E6025C,
     * else NTSC 0x02E6D354 */
    pp_st_u64(0x8002C360u, pp_ld_u64(0x8002C360u) * 3u / 4u);
    if (pp_ld_u32(0x8000030Cu) == 0) pp_zero(0x8000031Cu, 0x40);
    {
        u32 tv = pp_ld_u32(0x80000300u);
        pp_st_u32(0x8002C368u, tv == 0 ? 0x02F5B2D2u : tv == 2 ? 0x02E6025Cu : 0x02E6D354u);
    }
    return r;
}

static PPRet t_get_count(const PPArg *a) { RET0; (void)a; r.i = (u32)g_count; return r; }
/* osGetTime 0x800073B0: __osCurrentTime + (count - __osBaseCounter) */
static PPRet t_get_time(const PPArg *a)
{
    RET0; (void)a;
    u64 t = pp_ld_u64(A_CURTIME) + (u32)((u32)g_count - pp_ld_u32(A_BASECOUNT));
    r.i = (u32)(t >> 32); r.i2 = (u32)t;
    return r;
}
static PPRet t_nop(const PPArg *a) { RET0; (void)a; return r; }
static PPRet t_ret0(const PPArg *a) { RET0; (void)a; return r; }
static PPRet t_sp_task_load(const PPArg *a) { RET0; k_sp_task_load(AI(0)); return r; }
static PPRet t_sp_task_start(const PPArg *a) { RET0; k_sp_task_start(AI(0)); return r; }
/* osSpTaskYielded 0x80007730: SP status YIELDED (0x100) never set (tasks
 * complete atomically) -> 0; TASKDONE (0x80) clear -> no flag change */
static PPRet t_sp_yielded(const PPArg *a) { RET0; (void)a; r.i = 0; return r; }
/* osDpSetNextBuffer 0x80007B00: DPC registers; returns 0 (DP never busy) */
static PPRet t_dp_set_next(const PPArg *a) { RET0; (void)a; r.i = 0; return r; }
/* osAiSetNextBuffer 0x8000BE70 (buf, size). FIFO full (__osAiDeviceBusy
 * 0x8000FB60 != 0) -> -1, nothing written. Else as the ROM: the DMA address register
 * gets buf - 0x2000 when the static hdwrBugFlag (u8 0x8002C3C0) is set,
 * then the flag becomes ((buf + size) & 0x1FFF) == 0. That subtraction
 * compensates the AI's 8 KB-boundary address bug (the hardware adds the
 * 0x2000 back), so the samples the AI plays start at buf: the audio hook
 * receives buf (the played range), the register value is not a host
 * concept. Returns 0. */
static PPRet t_ai_next(const PPArg *a)
{
    RET0;
    u32 buf = AI(0), size = AI(1);
    if (g_ai_n == 2) { r.i = (u32)-1; return r; }
    u32 reg = pp_ld_u8(0x8002C3C0u) != 0 ? buf - 0x2000u : buf;
    pp_st_u8(0x8002C3C0u, ((buf + size) & 0x1FFFu) == 0 ? 1 : 0);
    (void)reg;   /* AI_DRAM_ADDR_REG; played = reg + (flag was set ? 0x2000 : 0) = buf */
    /* AI_LEN write: into the FIFO; an idle AI starts playing it at once */
    g_ai_len[g_ai_n++] = size;
    if (g_ai_n == 1) g_ai_end = g_count + ai_count_len(size);
    if (g_cfg && g_cfg->hooks.audio) g_cfg->hooks.audio(g_cfg->hooks.user, buf, size);
    r.i = 0; return r;
}

#define E(nm, ad, sg, rt, fn) static const PPPortInfo bi_##nm = { #nm, ad, sg, rt, 32, fn, 'h' };
E(osCreateThread,       0x80006F30u, "iiiiii", 'v', t_create_thread)
E(osStartThread,        0x80007080u, "i",      'v', t_start_thread)
E(osSetThreadPri,       0x80008380u, "ii",     'v', t_set_pri)
E(osStopThread,         0x8000BD90u, "i",      'v', t_stop_thread)
E(osDestroyThread,      0x8000FBA0u, "i",      'v', t_destroy_thread)
E(osYieldThread,        0x80010110u, "",       'v', t_yield)
E(osRecvMesg,           0x80007270u, "iii",    'i', t_recv)
E(osSendMesg,           0x800075E0u, "iii",    'i', t_send)
E(osJamMesg,            0x80007440u, "iii",    'i', t_jam)
E(osViSetEvent,         0x80006ED0u, "iii",    'v', t_vi_set_event)
E(osViSwapBuffer,       0x80007590u, "i",      'v', t_vi_swap)
E(osViGetCurrentFramebuffer, 0x80007790u, "",  'i', t_vi_get_cur)
E(osViGetNextFramebuffer, 0x800077D0u, "",     'i', t_vi_get_next)
E(osViSetMode,          0x80006D40u, "i",      'v', t_vi_set_mode)
E(osViBlack,            0x80006DA0u, "i",      'v', t_vi_black)
E(osCreateViManager,    0x80006A30u, "i",      'v', t_create_vimgr)
E(viMgrMain,            0x80006BB0u, "i",      'v', t_vimgr_main)
E(osCreatePiManager,    0x80008210u, "iiii",   'v', t_create_pimgr)
E(osPiStartDma,         0x80008630u, "iiiiiii", 'i', t_pi_start_dma)
E(osPiReadIo,           0x800081D0u, "ii",     'i', t_pi_read_io)
E(osInitialize,         0x80007E80u, "",       'v', t_os_initialize)
E(osGetCount,           0x8000C970u, "",       'i', t_get_count)
E(osGetTime,            0x800073B0u, "",       'l', t_get_time)
E(osInvalICache,        0x80008460u, "ii",     'v', t_nop)
E(osInvalDCache,        0x800084E0u, "ii",     'v', t_nop)
E(osWritebackDCacheAll, 0x80007810u, "",       'v', t_nop)
E(osSetIntMask,         0x800071D0u, "i",      'i', t_ret0)
E(osSpTaskLoad,         0x8000794Cu, "i",      'v', t_sp_task_load)
E(osSpTaskStartGo,      0x80007AB4u, "i",      'v', t_sp_task_start)
E(osSpTaskYielded,      0x80007730u, "i",      'i', t_sp_yielded)
E(osSpTaskYield,        0x80007B80u, "",       'v', t_nop)
E(osDpSetNextBuffer,    0x80007B00u, "iiii",   'i', t_dp_set_next)
E(__osSiRawStartDma,    0x8000E4B0u, "ii",     'i', t_si_dma)
E(__osSetCompare,       0x8000FB90u, "i",      'v', t_set_compare)
E(__osDisableInt,       0x8000C4B0u, "",       'i', t_disable_int)
E(__osRestoreInt,       0x8000C520u, "i",      'v', t_restore_int)
E(osAiSetNextBuffer,    0x8000BE70u, "ii",     'i', t_ai_next)
E(osViSetSpecialFeatures, 0x80007D20u, "i",    'v', t_vi_special)
#undef E

const PPPortInfo *const boot_os_entries[] = {
    &bi_osCreateThread, &bi_osStartThread, &bi_osSetThreadPri, &bi_osStopThread, &bi_osDestroyThread,
    &bi_osYieldThread, &bi_osRecvMesg, &bi_osSendMesg, &bi_osJamMesg, &bi_osViSetEvent, &bi_osViSwapBuffer,
    &bi_osViGetCurrentFramebuffer, &bi_osViGetNextFramebuffer, &bi_osViSetMode, &bi_osViBlack,
    &bi_osCreateViManager, &bi_viMgrMain, &bi_osCreatePiManager, &bi_osPiStartDma, &bi_osPiReadIo,
    &bi_osInitialize, &bi_osGetCount, &bi_osGetTime, &bi_osInvalICache, &bi_osInvalDCache,
    &bi_osWritebackDCacheAll, &bi_osSetIntMask, &bi_osSpTaskLoad, &bi_osSpTaskStartGo, &bi_osSpTaskYielded,
    &bi_osSpTaskYield, &bi_osDpSetNextBuffer, &bi___osSiRawStartDma, &bi___osSetCompare, &bi___osDisableInt, &bi___osRestoreInt,
    &bi_osAiSetNextBuffer, &bi_osViSetSpecialFeatures, NULL
};

/* ---- power on --------------------------------------------------------------- */
int boot_run(const BootConfig *cfg)
{
    g_cfg = cfg;
    boot_res_thread_name = boot_os_current_name;     /* names the thread in the cartridge log (docs/074) */
    if (boot_res_open(cfg->resources) != 0) return -1;
    pp_rt_init();
    pp_spin_hook = boot_os_spin;          /* ports' busy-waits hand on hardware time (batch 16, pp_spin) */
    boot_install();
    if (boot_res_power_on() != 0) return -1;
    boot_pak_power_on();                             /* accessories inserted before power-on are no "change" */
    pthread_mutex_lock(&g_mx);
    /* the CPU starts at 0x80000400 (the IPL3 jumps there); the power-on
     * context is a pseudo-thread that never runs again once the boot code
     * starts the idle thread (osStartThread from no thread = dispatch) */
    {
        /* run the entry on a host thread of its own so this caller can wait */
        static BootThread boot0;
        memset(&boot0, 0, sizeof boot0);
        pthread_cond_init(&boot0.cv, NULL);
        boot0.addr = 0; boot0.entry = 0x80000400u; boot0.pri = -1; boot0.state = T_RUNNING;
        boot0.stack_top = 0x80800000u + 0x2000u;   /* bottom slice of the scratch */
        g_cur = &boot0;
        boot0.host_started = 1;
        pthread_attr_t at; pthread_attr_init(&at); pthread_attr_setstacksize(&at, 8u << 20);
        if (pthread_create(&boot0.th, &at, host_thread_main, &boot0) != 0) gc_fatal("boot: pthread_create");
        pthread_attr_destroy(&at);
    }
    while (!g_stop) pthread_cond_wait(&g_done_cv, &g_mx);
    pthread_mutex_unlock(&g_mx);
    return g_stopped_rc;
}

/* the boot pseudo-thread is not an OS thread: osStartThread from it must
 * dispatch without returning (it is "not running" as far as libultra knows) */

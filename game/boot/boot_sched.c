/*
 * boot_sched — the game's RCP scheduler.
 *
 * The libultra-style "sched" module at 0x80000450..0x80001350, hand-ported from the ROM,
 * named after the libultra scheduler it follows (osCreateScheduler, __scMain, ...).
 * The scheduler (OSSched, heap_types.spec) is the root `sched`: its two message types, the interrupt and command
 * queues with their slots, the scheduler thread, the client list, the audio and graphics task lists (head and
 * tail), the tasks the RSP and RDP are running, the retrace count and the audio flag. A task is an OSScTask
 * (next, state flags, task flags, frame buffer, the embedded OSTask's type and RDP output buffer and size,
 * reply queue and message).
 * Globals: taskcount (graphics tasks in flight; game_loop spins on it), pending_fb (the pending
 * framebuffer), lastswap (the frame count of the last swap), cur_aud (the last audio task), audiotime (u64),
 * retracetime (u64), gfxtime (u64: the retrace time at the start of the graphics task), rdptime (the RDP time
 * of the last graphics task).
 *
 * ROM: 0x80000450  osCreateScheduler
 * ROM: 0x8000063C  __scMain
 * ROM: 0x80000780  __scMainCmd (sched_main_cmd)
 * ROM: 0x80000880  __scHandleRetrace
 * ROM: 0x80000950  __scHandleRSP
 * ROM: 0x80000ACC  __scHandleRDP
 * ROM: 0x80000BA4  __scTaskReady
 * ROM: 0x80000C54  __scTaskComplete
 * ROM: 0x80000D6C  __scAppendList
 * ROM: 0x80000E20  __scExec
 * ROM: 0x80000F88  __scYield
 * ROM: 0x80000FE8  __scSchedule
 * ROM: 0x80001D60  vi_mode_tick
 *
 * Native: the scheduler, its clients and the tasks are typed records; the task lists are the records' own next links; the two task slots of a call
 * (__scSchedule's RSP and RDP task out parameters) are locals of the callers. The scheduler's two message queues and its thread are platform objects
 * (nat_platform.h) that bs_create_scheduler makes and the record points at; a message that carries a task is the task's pointer, the retrace message
 * of a client the scheduler's own pointer. The libultra calls (message queues, threads, the VI manager, the SP / DP task start, the time and the VI
 * framebuffer) are direct calls of the platform (nat_platform.h, nat_hw.h). The scheduler thread starts from a function pointer. What is left of
 * ROM addresses is the registry edge at the end of the file (boot_adapters.c registers the thunks), the reply queue of a task (OSScTask.reply_queue,
 * a word its producers, the frame and audio task submission, write) and cur_aud (a word the audio thread reads).
 *
 * dc-direct: 0x80000950=boot/boot_sched.c, 0x80000ACC=boot/boot_sched.c, 0x80000BA4=boot/boot_sched.c, 0x80000C54=boot/boot_sched.c, 0x80000D6C=boot/boot_sched.c, 0x80000E20=boot/boot_sched.c, 0x80000F88=boot/boot_sched.c, 0x80000FE8=boot/boot_sched.c, 0x80000880=boot/boot_sched.c, 0x80000780=boot/boot_sched.c, 0x80001D60=boot/boot_sched.c
 */
#include <stddef.h>
#include "boot.h"
#include "boot/boot_vi.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_args.h"
#include "native/nat_bounds.h"
#include "native/nat_hw.h"
#include "native/nat_platform.h"

void bs_create_scheduler(OSSched *sc, void *stack, s32 pri, u32 mode, u32 fields);
void osScAddClient(OSSched *sc, OSScClient *client, OSMesgQueue *queue);
void bs_main(OSSched *sc);
void bs_main_cmd(OSSched *sc);
void bs_on_retrace(OSSched *sc);
void bs_handle_rsp(OSSched *sc);
void bs_handle_rdp(OSSched *sc);
OSScTask *bs_task_ready(OSSched *sc, OSScTask *t);
s32 bs_task_complete(OSSched *sc, OSScTask *t);
void bs_append_list(OSSched *sc, OSScTask *t);
void bs_exec(OSSched *sc, OSScTask *rsp, OSScTask *rdp);
void bs_yield(OSSched *sc);
s32 bs_schedule(OSSched *sc, OSScTask **rsp, OSScTask **rdp, s32 available);
void bs_vi_mode_tick(void);

/* message kinds the scheduler thread receives on its interrupt queue (ROM constants) */
#define MSG_RETRACE 0x29A
#define MSG_SP_DONE 0x29B
#define MSG_DP_DONE 0x29C
#define MSG_PRE_NMI 0x29D
#define MSG_COMMAND 0x29E
#define MSG_KINDS 5
/* task states and flags */
#define STATE_RDP_PENDING 1
#define STATE_RSP_PENDING 2
#define STATE_YIELD_REQUESTED 0x10
#define STATE_YIELDED 0x20
#define TASK_SWAP_FRAME 0x20
#define TASK_LAST_OF_FRAME 0x40
#define TASK_KIND_MASK 7
#define TASK_YIELDABLE 0x10
#define TASK_GRAPHICS 1
#define TASK_AUDIO 2
/* available processors: bit 1 the RSP, bit 0 the RDP */
#define AVAILABLE_RSP 2
#define AVAILABLE_RDP 1
#define SWAP_MIN_RETRACES 2u
#define SCHEDULER_THREAD_ID 4
#define SLOTS 8                       /* messages each of the scheduler's queues holds */

/* the scheduler's platform objects: the two queues with their slot buffers and the thread */
static OSMesgQueue interrupt_queue, command_queue;
static OSMesg interrupt_slots[SLOTS], command_slots[SLOTS];
static OSThread scheduler_thread;

/* the processors that are free */
static s32 available_processors(const OSSched *sc)
{
    return (sc->rsp_task == NULL) << 1 | (sc->rdp_task == NULL);
}
/* an event message of the scheduler's interrupt queue: a constant kind */
static OSMesg kind_message(u32 kind) { return (OSMesg)(uintptr_t)kind; }
/* the queue a task replies to (OSScTask.reply_queue holds the queue's address word until its producers store the pointer) */
static OSMesgQueue *reply_queue_of(const OSScTask *t) { return (OSMesgQueue *)nat_ptr(t->reply_queue); }
/* the thread the scheduler runs: its entry takes the scheduler record */
static void scheduler_entry(void *sc) { bs_main((OSSched *)sc); }

/* osScAddClient 0x800005D4: links the client at the head of the scheduler's client list and gives it the queue its retrace messages go to
 * (the ROM masks interrupts around the three stores; a thread switch cannot happen inside them) */
void osScAddClient(OSSched *sc, OSScClient *client, OSMesgQueue *queue)
{
    client->queue = queue;
    client->next = sc->client_list;
    sc->client_list = client;
}

/* osCreateScheduler 0x80000450 (sc, stack, priority, viModeIndex u8, numFields u8): the stack is the host thread's own */
void bs_create_scheduler(OSSched *sc, void *stack, s32 pri, u32 mode, u32 fields)
{
    taskcount = 0;
    sc->rsp_task = NULL;
    sc->rdp_task = NULL;
    sc->client_list = NULL;
    sc->retrace_count = 0;
    sc->audio_head = NULL;
    sc->gfx_head = NULL;
    sc->audio_tail = NULL;
    sc->gfx_tail = NULL;
    sc->retrace_msg = 1;
    sc->prenmi_msg = 4;
    sc->interrupt_queue = &interrupt_queue;
    sc->command_queue = &command_queue;
    sc->thread = &scheduler_thread;
    osCreateMesgQueue(sc->interrupt_queue, interrupt_slots, SLOTS);
    osCreateMesgQueue(sc->command_queue, command_slots, SLOTS);
    osCreateViManager(0xFE);
    osViSetMode(&NAT_AT(vi_mode_table, mode & 0xFF));
    osViBlack(1);
    osSetEventMesg(OS_EVENT_SP, sc->interrupt_queue, kind_message(MSG_SP_DONE));
    osSetEventMesg(OS_EVENT_DP, sc->interrupt_queue, kind_message(MSG_DP_DONE));
    osSetEventMesg(OS_EVENT_PRENMI, sc->interrupt_queue, kind_message(MSG_PRE_NMI));
    osSetEventMesg(OS_EVENT_SW1, sc->interrupt_queue, kind_message(MSG_COMMAND));
    osViSetEvent(sc->interrupt_queue, kind_message(MSG_RETRACE), fields & 0xFF);
    osCreateThread(sc->thread, SCHEDULER_THREAD_ID, scheduler_entry, sc, stack, pri);
    osStartThread(sc->thread);
}

/* __scSchedule-and-run 0x80000780 [func_80000780]: drain the command queue
 * into the task lists, then yield the RSP to audio or start what can run */
void bs_main_cmd(OSSched *sc)
{
    OSScTask *rsp = NULL;         /* the frame's +0x1C */
    OSScTask *rdp = NULL;         /* +0x18 */
    s32 available;                /* +0x20 */
    OSScTask *task;

    while (osRecvMesg(sc->command_queue, (OSMesg *)&task, OS_MESG_NOBLOCK) != -1)
        bs_append_list(sc, task);
    if (sc->audio_pending != 0 && sc->audio_head != NULL && sc->rsp_task != NULL) {
        bs_yield(sc);
        return;
    }
    available = available_processors(sc);
    if (bs_schedule(sc, &rsp, &rdp, available) != available)
        bs_exec(sc, rsp, rdp);
}

/* __scHandleRetrace 0x80000880 [sched_on_retrace] */
void bs_on_retrace(OSSched *sc)
{
    OSScClient *client;

    sc->retrace_count = sc->retrace_count + 1;
    if (pending_fb != 0 && sc->retrace_count - lastswap >= SWAP_MIN_RETRACES) {
        osViSwapBuffer(pending_fb);
        bs_vi_mode_tick();
        lastswap = sc->retrace_count;
        pending_fb = 0;
    }
    for (client = sc->client_list; client != NULL; client = client->next)
        osSendMesg(client->queue, sc, OS_MESG_NOBLOCK);
}

/* the processors that are free after a task event: start what can run */
static void schedule_tail(OSSched *sc)
{
    OSScTask *rsp = NULL;
    OSScTask *rdp = NULL;
    const s32 available = available_processors(sc);

    if (bs_schedule(sc, &rsp, &rdp, available) != available)
        bs_exec(sc, rsp, rdp);
}

/* __scHandleRSP 0x80000950 [func_80000950] */
void bs_handle_rsp(OSSched *sc)
{
    OSScTask *t = sc->rsp_task;

    sc->rsp_task = NULL;
    if ((t->state & STATE_YIELD_REQUESTED) && osSpTaskYielded(t) != 0) {
        t->state = t->state | STATE_YIELDED;
        if ((t->flags & TASK_KIND_MASK) == 3) {
            t->next = sc->gfx_head;
            sc->gfx_head = t;
            if (sc->gfx_tail == NULL)
                sc->gfx_tail = t;
        }
    } else {
        /* the ROM tests flags & 0x40 and type == 2 here; both paths continue alike */
        t->state = t->state & ~(u32)STATE_RSP_PENDING;
        bs_task_complete(sc, t);
    }
    schedule_tail(sc);
}

/* __scHandleRDP 0x80000ACC [func_80000ACC] */
void bs_handle_rdp(OSSched *sc)
{
    OSScTask *t = sc->rdp_task;

    sc->rdp_task = NULL;
    t->state = t->state & ~(u32)STATE_RDP_PENDING;
    bs_task_complete(sc, t);
    schedule_tail(sc);
}

/* __scTaskReady 0x80000BA4 [func_80000BA4]: t if its framebuffer may be drawn */
OSScTask *bs_task_ready(OSSched *sc, OSScTask *t)
{
    u32 current;
    u32 next;

    if (t == NULL)
        return NULL;
    current = osViGetCurrentFramebuffer();
    next = osViGetNextFramebuffer();
    if (next != current)
        return NULL;
    if (pending_fb != 0 && sc->retrace_count - lastswap < SWAP_MIN_RETRACES)
        return NULL;
    return t;
}

/* __scTaskComplete 0x80000C54 [sched_on_rdp_done] */
s32 bs_task_complete(OSSched *sc, OSScTask *t)
{
    if (t->state & (STATE_RDP_PENDING | STATE_RSP_PENDING))
        return 0;
    (void)osSendMesg(reply_queue_of(t), (OSMesg)(uintptr_t)t->reply_msg, OS_MESG_BLOCK);
    if (t->task_type == TASK_GRAPHICS) {
        u32 flags = t->flags;

        taskcount = (s16)(taskcount - 1);
        if ((flags & TASK_LAST_OF_FRAME) && (flags & TASK_SWAP_FRAME)) {
            if (sc->retrace_count - lastswap >= SWAP_MIN_RETRACES) {
                lastswap = sc->retrace_count;
                osViSwapBuffer(t->framebuffer);
                bs_vi_mode_tick();
            } else {
                pending_fb = t->framebuffer;
            }
        }
    }
    return 1;
}

/* __scAppendList 0x80000D6C [func_80000D6C] (leaf; the ROM keeps the type in its 8-byte frame) */
void bs_append_list(OSSched *sc, OSScTask *t)
{
    if (t->task_type == TASK_AUDIO) {
        if (sc->audio_tail != NULL)
            sc->audio_tail->next = t;
        else
            sc->audio_head = t;
        sc->audio_tail = t;
        sc->audio_pending = 1;
    } else {
        if (sc->gfx_tail != NULL)
            sc->gfx_tail->next = t;
        else
            sc->gfx_head = t;
        sc->gfx_tail = t;
    }
    t->next = NULL;
    t->state = t->flags & (STATE_RDP_PENDING | STATE_RSP_PENDING);
}

/* __scExec 0x80000E20 [sched_start_task] */
void bs_exec(OSSched *sc, OSScTask *rsp, OSScTask *rdp)
{
    if (rsp != NULL) {
        if (rsp->task_type == TASK_AUDIO) {
            audiotime = osGetTime();
            cur_aud = nat_map_n64(rsp);
        } else if (!(rsp->state & STATE_YIELDED)) {
            gfxtime = retracetime;
        }
        osWritebackDCacheAll();
        rsp->state = rsp->state & ~(u32)(STATE_YIELD_REQUESTED | STATE_YIELDED);
        osSpTaskLoad(rsp);
        osSpTaskStartGo(rsp);
        sc->rsp_task = rsp;
        if (rsp == rdp)
            sc->rdp_task = rdp;
    }
    if (rdp != NULL && rdp != rsp) {
        const OSScSize *size = rdp->rdp_size;

        (void)osDpSetNextBuffer(rdp->rdp_buffer, (u64)size->high << 32 | size->low);
        sc->rdp_task = rdp;
    }
}

/* __scYield 0x80000F88 [func_80000F88] */
void bs_yield(OSSched *sc)
{
    OSScTask *t = sc->rsp_task;

    if (t->task_type == TASK_GRAPHICS) {
        t->state = t->state | STATE_YIELD_REQUESTED;
        osSpTaskYield();
    }
}

/* the list the task just taken from the head of leaves: the next task is the head, and an empty list has no tail */
static void gfx_list_pop(OSSched *sc)
{
    sc->gfx_head = sc->gfx_head->next;
    if (sc->gfx_head == NULL)
        sc->gfx_tail = NULL;
}

/* __scSchedule 0x80000FE8 [func_80000FE8] (sc, *sp, *dp, availRCP) -> availRCP */
s32 bs_schedule(OSSched *sc, OSScTask **rsp, OSScTask **rdp, s32 available)
{
    s32 left = available;
    OSScTask *gfx = sc->gfx_head;
    OSScTask *aud = sc->audio_head;

    if (sc->audio_pending != 0 && (left & AVAILABLE_RSP)) {
        if (gfx != NULL && (gfx->flags & TASK_YIELDABLE)) {
            *rsp = gfx;
            left &= ~AVAILABLE_RSP;
        } else {
            *rsp = aud;
            left &= ~AVAILABLE_RSP;
            sc->audio_pending = 0;
            sc->audio_head = sc->audio_head->next;
            if (sc->audio_head == NULL)
                sc->audio_tail = NULL;
        }
    } else if (bs_task_ready(sc, gfx) != NULL) {
        u32 kind = (gfx->flags & TASK_KIND_MASK) - 1;   /* jump table 0x8002D4A4: 2,6,7 -> B; 3 -> A */

        if (kind == 2) {                                /* OS_SC_XBUS (RSP+RDP together) */
            if (gfx->state & STATE_YIELDED) {
                if (left & AVAILABLE_RSP) {
                    *rsp = gfx;
                    left &= ~AVAILABLE_RSP;
                    if (gfx->state & STATE_RDP_PENDING) {
                        *rdp = gfx;
                        left &= ~AVAILABLE_RDP;
                        /* the ROM then compares sc->curRDPTask with gfx; no effect */
                    }
                    gfx_list_pop(sc);
                }
            } else if (left == (AVAILABLE_RSP | AVAILABLE_RDP)) {
                *rsp = gfx;
                *rdp = *rsp;
                left &= ~(AVAILABLE_RSP | AVAILABLE_RDP);
                gfx_list_pop(sc);
            }
        } else if (kind == 1 || kind == 5 || kind == 6) {   /* OS_SC_DRAM / DP_ONLY variants */
            if (gfx->state & STATE_RSP_PENDING) {
                if (left & AVAILABLE_RSP) {
                    *rsp = gfx;
                    left &= ~AVAILABLE_RSP;
                }
            } else if ((gfx->state & STATE_RDP_PENDING) && (left & AVAILABLE_RDP)) {
                *rdp = gfx;
                left &= ~AVAILABLE_RDP;
                gfx_list_pop(sc);
            }
        }
    }
    if (left != available)
        left = bs_schedule(sc, rsp, rdp, left);
    return left;
}

/* __scMain 0x8000063C [func_8000063C]: the scheduler thread (pri 0xC) */
void bs_main(OSSched *sc)
{
    for (;;) {
        OSMesg message;
        u32 kind;

        osRecvMesg(sc->interrupt_queue, &message, OS_MESG_BLOCK);
        kind = (u32)(uintptr_t)message - MSG_RETRACE;
        if (kind >= MSG_KINDS)
            continue;
        switch (kind) {
        case 0: {                                  /* 0x29A VI retrace */
            retracetime = osGetTime();
            bs_on_retrace(sc);
            bs_main_cmd(sc);
            break;
        }
        case 1:                                    /* 0x29B SP done */
            bs_handle_rsp(sc);
            break;
        case 2: {                                  /* 0x29C DP done */
            u64 now = osGetTime();

            rdptime = (u32)(now - gfxtime);
            bs_handle_rdp(sc);
            break;
        }
        case 3: {                                  /* 0x29D pre-NMI: tell every client */
            OSScClient *client;

            for (client = sc->client_list; client != NULL; client = client->next)
                osJamMesg(client->queue, &sc->prenmi_msg, OS_MESG_BLOCK);
            break;
        }
        case 4:                                    /* 0x29E SW1: run the command queue */
            bs_main_cmd(sc);
            break;
        }
    }
}

/* 0x80001D60 [func_80001D60]: after a swap, count down a pending VI mode change (the swaps left are the high halfword of the pending word, the
 * new OSViMode record is the mode built in the viewport buffer, the old one the entry of the mode table the game selected) */
void bs_vi_mode_tick(void)
{
    gViewportOffsetXExtra_t *pending = &gViewportOffsetXExtra[3];
    const OSViMode *selected;
    s16 counter;

    if ((s16)(pending->unk_0 >> 16) == 0)
        return;
    counter = (s16)((s16)(pending->unk_0 >> 16) - 1);
    pending->unk_0 = (pending->unk_0 & 0xFFFFu) | ((u32)(u16)counter << 16);
    if (counter != 0)
        return;
    selected = (const OSViMode *)nat_map_host(gViewportStruct.unk_0);
    if ((selected->field[0].y_scale & 0xFFFF) == (nat_vi.current->field[0].y_scale & 0xFFFF))
        osViBlack(0);
    osViSetMode(nat_vi.current);
    osViSetSpecialFeatures(0xAA);
}

/* ---- registry entries (installed by boot_adapters.c: the PPArg words are the N64 addresses of the records) ------------------------------------ */
#define RET0 PPRet r; memset(&r, 0, sizeof r)
#define SCHED(k) ((OSSched *)nat_ptr(a[k].v.i))
#define TASK(k) task_at(a[k].v.i)
static OSScTask *task_at(u32 n64) { return n64 != 0 ? (OSScTask *)nat_obj_at(NAT_SID_OSScTask, n64) : NULL; }
static u32 n64_of(const OSScTask *t) { return t != NULL ? nat_map_n64(t) : 0; }
PPRet bs_thunk_create(const PPArg *a)  { RET0; bs_create_scheduler(SCHED(0), (void *)(uintptr_t)a[1].v.i, (s32)a[2].v.i, a[3].v.i, a[4].v.i); return r; }
PPRet bs_thunk_main(const PPArg *a)    { RET0; bs_main(SCHED(0)); return r; }
PPRet bs_thunk_main_cmd(const PPArg *a){ RET0; bs_main_cmd(SCHED(0)); return r; }
PPRet bs_thunk_retrace(const PPArg *a) { RET0; bs_on_retrace(SCHED(0)); return r; }
PPRet bs_thunk_rsp(const PPArg *a)     { RET0; bs_handle_rsp(SCHED(0)); return r; }
PPRet bs_thunk_rdp(const PPArg *a)     { RET0; bs_handle_rdp(SCHED(0)); return r; }
PPRet bs_thunk_ready(const PPArg *a)   { RET0; r.i = n64_of(bs_task_ready(SCHED(0), TASK(1))); return r; }
PPRet bs_thunk_complete(const PPArg *a){ RET0; r.i = (u32)bs_task_complete(SCHED(0), TASK(1)); return r; }
PPRet bs_thunk_append(const PPArg *a)  { RET0; bs_append_list(SCHED(0), TASK(1)); return r; }
PPRet bs_thunk_exec(const PPArg *a)    { RET0; bs_exec(SCHED(0), TASK(1), TASK(2)); return r; }
PPRet bs_thunk_yield(const PPArg *a)   { RET0; bs_yield(SCHED(0)); return r; }
PPRet bs_thunk_vi_tick(const PPArg *a) { RET0; (void)a; bs_vi_mode_tick(); return r; }
PPRet bs_thunk_schedule(const PPArg *a)
{
    RET0;
    /* the two task slots are words of the caller's frame: read in, written back when the call picked a task */
    OSScTask *rsp = task_at(nat_ld_u32(a[1].v.i));
    OSScTask *rdp = task_at(nat_ld_u32(a[2].v.i));
    OSScTask *rsp_before = rsp;
    OSScTask *rdp_before = rdp;

    r.i = (u32)bs_schedule(SCHED(0), &rsp, &rdp, (s32)a[3].v.i);
    if (rsp != rsp_before)
        nat_st_u32(a[1].v.i, n64_of(rsp));
    if (rdp != rdp_before)
        nat_st_u32(a[2].v.i, n64_of(rdp));
    return r;
}

/*
 * boot_sched — the game's RCP scheduler.
 *
 * The libultra-style "sched" module, hand-ported from the ROM,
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
 * ROM: 0x80000450  osCreateScheduler (bs_create_scheduler)
 * ROM: 0x8000063C  __scMain (bs_main)
 * ROM: 0x80000780  __scMainCmd (sched_main_cmd, bs_main_cmd)
 * ROM: 0x80000880  __scHandleRetrace (bs_on_retrace)
 * ROM: 0x80000950  __scHandleRSP (bs_handle_rsp)
 * ROM: 0x80000ACC  __scHandleRDP (bs_handle_rdp)
 * ROM: 0x80000BA4  __scTaskReady
 * ROM: 0x80000C54  __scTaskComplete (bs_task_complete)
 * ROM: 0x80000D6C  __scAppendList (bs_append_list)
 * ROM: 0x80000E20  __scExec (bs_exec)
 * ROM: 0x80000F88  __scYield (bs_yield)
 * ROM: 0x80000FE8  __scSchedule (bs_schedule)
 * ROM: 0x80001D60  vi_mode_tick (display_mode_tick, bs_vi_mode_tick)
 *
 * Native: the scheduler, its clients and the tasks are typed records; the task lists are the records' own next links; the two task slots of a call
 * (__scSchedule's RSP and RDP task out parameters) are locals of the callers. The scheduler's two message queues and its thread are platform objects
 * (nat_platform.h) that bs_create_scheduler makes and the record points at; a message that carries a task is the task's pointer, the retrace message
 * of a client the scheduler's own pointer. The libultra calls (message queues, threads, the VI manager, the SP / DP task start, the time and the VI
 * framebuffer) are direct calls of the platform (nat_platform.h, nat_hw.h). The scheduler thread starts from a function pointer. The reply queue of a task
 * (OSScTask.reply_queue) is still a word its producers, the frame and audio task submission, write.
 *
 */
#include <string.h>
#include <stddef.h>
#include "boot/boot_vi.h"
#include "native/nat_bounds.h"
#include "native/nat_hw.h"
#include "native/nat_gbi.h"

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

/* the entry's .bss clear on a reset (boot_spine.c bsp_entry): the scheduler's queues, their slots (sched + 0x40 / + 0x78, the slots after them) and its
 * thread record (sched + 0xB0) to zero; osCreateScheduler makes them again */
void bs_sched_bss_clear(void)
{
    nat_queue_zero(&interrupt_queue);
    nat_queue_zero(&command_queue);
    memset(interrupt_slots, 0, sizeof interrupt_slots);
    memset(command_slots, 0, sizeof command_slots);
    nat_thread_zero(&scheduler_thread);
}

/* the processors that are free */
static s32 available_processors(const OSSched *sc)
{
    return (sc->rsp_task == NULL) << 1 | (sc->rdp_task == NULL);
}
/* an event message of the scheduler's interrupt queue: a constant kind */
static OSMesg kind_message(u32 kind) { return (OSMesg)(uintptr_t)kind; }
/* the thread the scheduler runs: its entry takes the scheduler record */
static void scheduler_entry(void *sc) { bs_main((OSSched *)sc); }

/* ROM: 0x800005D4 osScAddClient
 * Links the client at the head of the scheduler's client list and gives it the queue its retrace messages go to
 * (the ROM masks interrupts around the three stores; a thread switch cannot happen inside them) */
void osScAddClient(OSSched *sc, OSScClient *client, OSMesgQueue *queue)
{
    client->queue = queue;
    client->next = sc->client_list;
    sc->client_list = client;
}

/* the scheduler's platform objects: the record points at its two message queues (made empty, SLOTS messages each) and its thread record
 * (osCreateScheduler; the differential harness makes them for a case that starts after boot) */
void bs_sched_objects(OSSched *sc)
{
    sc->interrupt_queue = &interrupt_queue;
    sc->command_queue = &command_queue;
    sc->thread = &scheduler_thread;
    osCreateMesgQueue(sc->interrupt_queue, interrupt_slots, SLOTS);
    osCreateMesgQueue(sc->command_queue, command_slots, SLOTS);
}

/* ROM: 0x80000450 osCreateScheduler
 * (sc, stack, priority, viModeIndex u8, numFields u8): the stack is the host thread's own */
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
    bs_sched_objects(sc);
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

/* __scSchedule-and-run: drain the command queue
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

/* ROM: 0x80000880 __scHandleRetrace */
void bs_on_retrace(OSSched *sc)
{
    OSScClient *client;

    sc->retrace_count = sc->retrace_count + 1;
    if (pending_fb != NULL && sc->retrace_count - lastswap >= SWAP_MIN_RETRACES) {
        osViSwapBuffer(gfx_address_of(pending_fb));
        bs_vi_mode_tick();
        lastswap = sc->retrace_count;
        pending_fb = NULL;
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

/* ROM: 0x80000950 __scHandleRSP */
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

/* ROM: 0x80000ACC __scHandleRDP */
void bs_handle_rdp(OSSched *sc)
{
    OSScTask *t = sc->rdp_task;

    sc->rdp_task = NULL;
    t->state = t->state & ~(u32)STATE_RDP_PENDING;
    bs_task_complete(sc, t);
    schedule_tail(sc);
}

/* ROM: 0x80000BA4 __scTaskReady: t if its framebuffer may be drawn */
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
    if (pending_fb != NULL && sc->retrace_count - lastswap < SWAP_MIN_RETRACES)
        return NULL;
    return t;
}

/* ROM: 0x80000C54 __scTaskComplete */
s32 bs_task_complete(OSSched *sc, OSScTask *t)
{
    if (t->state & (STATE_RDP_PENDING | STATE_RSP_PENDING))
        return 0;
    (void)osSendMesg(t->reply_queue, (OSMesg)t->reply_msg, OS_MESG_BLOCK);
    if (t->task_type == TASK_GRAPHICS) {
        u32 flags = t->flags;

        taskcount = (s16)(taskcount - 1);
        if ((flags & TASK_LAST_OF_FRAME) && (flags & TASK_SWAP_FRAME)) {
            if (sc->retrace_count - lastswap >= SWAP_MIN_RETRACES) {
                lastswap = sc->retrace_count;
                osViSwapBuffer(gfx_address_of(t->framebuffer));   /* the VI's frame buffer register: the display address word */
                bs_vi_mode_tick();
            } else {
                pending_fb = t->framebuffer;
            }
        }
    }
    return 1;
}

/* ROM: 0x80000D6C __scAppendList (leaf; the ROM keeps the type in its 8-byte frame) */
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

/* ROM: 0x80000E20 __scExec */
void bs_exec(OSSched *sc, OSScTask *rsp, OSScTask *rdp)
{
    if (rsp != NULL) {
        if (rsp->task_type == TASK_AUDIO) {
            audiotime = osGetTime();
            cur_aud = rsp;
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

/* ROM: 0x80000F88 __scYield */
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

/* ROM: 0x80000FE8 __scSchedule (sc, *sp, *dp, availRCP) -> availRCP */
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
        u32 kind = (gfx->flags & TASK_KIND_MASK) - 1;   /* jump table: 2,6,7 -> B; 3 -> A */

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

/* ROM: 0x8000063C __scMain: the scheduler thread (pri 0xC) */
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

/* ROM: 0x80001D60: after a swap, count down a pending VI mode change (the swaps left are the high halfword of the pending word, the
 * new OSViMode record is the mode built in the viewport buffer, the old one the entry of the mode table the game selected) */
void bs_vi_mode_tick(void)
{
    gViewportOffsetXExtra_t *pending = &gViewportOffsetXExtra[3];
    const OSViMode *selected;
    s16 counter;

    if ((s16)(pending->word0 >> 16) == 0)
        return;
    counter = (s16)((s16)(pending->word0 >> 16) - 1);
    pending->word0 = (pending->word0 & 0xFFFFu) | ((u32)(u16)counter << 16);
    if (counter != 0)
        return;
    selected = bv_base_mode();
    if ((selected->field[0].y_scale & 0xFFFF) == (bv_mode_in_force()->field[0].y_scale & 0xFFFF))
        osViBlack(0);
    osViSetMode(bv_mode_in_force());
    osViSetSpecialFeatures(0xAA);
}

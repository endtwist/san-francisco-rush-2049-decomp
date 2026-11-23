/*
 * audio_thread — host drivers for the audio-side threads.
 *
 * Each thread body is the loop body of the game's own thread entry, with the
 * blocking osRecvMesg replaced by a non-blocking receive of the one message the
 * host has just delivered. The queues are the platform queues of nat_queues.h, the
 * messages pointers (NatSchedMsg records, SndCmdSlot commands); the audio clock and
 * the engine state are the model's.
 *
 * gc_audio_vi_tick runs one video frame of the audio side in thread-priority
 * order: audio tasks already posted to the scheduler, the AI buffer-done steps,
 * the retrace messages, the sound-command thread, the audio thread (MusyX frame
 * callback), the DMA-list thread, then the audio tasks again.
 * gc_audio_sp_task_start stands in for the RSP: it hands an M_AUDTASK OSTask to
 * the mixer.
 *
 * ROM: none (C helper)
 */
#include "../runtime/pp_rt.h"
#include "audio_thread.h"
#include "audio_out.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_queues.h"
#include <stdio.h>
void pp_snd_pre_nmi(void);
void pp_snd_audio_frame(void);
void pp_dma_message_handle(void);   /* memory/dma_thread_main.c */
void musyx_sound_cmd_handle(OSMesg msg);   /* sound_cmd_thread.c: the thread's loop body */

void (*gc_audio_task_hook)(u32 data_ptr, u32 nsfd);

static s32 recv_nb(OSMesgQueue *q, OSMesg *slot)
{
    return osRecvMesg(q, slot, OS_MESG_NOBLOCK);
}

static s32 send_nb(OSMesgQueue *q, OSMesg msg)
{
    return osSendMesg(q, msg, OS_MESG_NOBLOCK);
}

/* the scheduler's retrace message (the first s16 of the scheduler record is the kind) */
static const NatSchedMsg retrace_message = { NAT_SCHED_MSG_RETRACE };

s32 gc_audio_post_retrace(void)
{
    return osSendMesg(nat_queue(NAT_Q_AUDIO_CLIENT), (OSMesg)&retrace_message, OS_MESG_NOBLOCK);
}

s32 gc_audio_sp_task_start(const OSScTask *task)
{
    u32 data, n;
    if (task->task_type != 2)                        /* OSTask.type: M_AUDTASK */
        return -1;
    data = task->data_ptr;                           /* the first SFD block */
    n = task->data_size;                             /* the SFD count */
    if (gc_audio_task_hook)
        gc_audio_task_hook(data, n);
    return gc_audio_submit_sfd(data, n);
}

/* __scTaskComplete for an audio task: done message, current RSP task cleared (__scHandleRSP) */
static void complete_task(OSScTask *task)
{
    if (sched.rsp_task == task)
        sched.rsp_task = NULL;
    send_nb(task->reply_queue, (OSMesg)task->reply_msg);
}

s32 gc_audio_sched_audio_tasks(void)
{
    OSMesgQueue *tq = sched.command_queue, *iq = sched.interrupt_queue;
    s32 n = tq->msgCount, ran = 0, i;
    for (i = 0; i < n; i++) {
        OSMesg m = NULL;
        if (recv_nb(tq, &m) != 0)
            break;
        if (m != NULL && ((OSScTask *)m)->task_type == 2) {
            gc_audio_sp_task_start((OSScTask *)m);
            complete_task((OSScTask *)m);
            ran++;
            {   /* consume the matching wake-up 0x29E, keep every other message in order */
                s32 k = iq->msgCount, j, taken = 0;
                for (j = 0; j < k; j++) {
                    OSMesg wake = NULL;
                    if (recv_nb(iq, &wake) != 0) break;
                    if (!taken && (uintptr_t)wake == 0x29Eu) { taken = 1; continue; }
                    send_nb(iq, wake);
                }
            }
        } else {
            send_nb(tq, m);                          /* not ours: back to the tail */
        }
    }
    return ran;
}

s32 gc_audio_thread_step(void)
{
    OSMesg message = NULL;
    s16 type;
    if (osRecvMesg(nat_queue(NAT_Q_AUDIO_CLIENT), &message, OS_MESG_NOBLOCK) != 0)
        return -1;
    type = ((const NatSchedMsg *)message)->type;
    switch (type) {
    case NAT_SCHED_MSG_RETRACE: {
        if (cb_frame != 0) {
            /* ROM: spin while the scheduler's current RSP task is the audio task. On the host
             * the RSP stage is synchronous, so a task still current here is one a dump caught
             * in flight: finish it (RSP stage + __scTaskComplete) instead of spinning. */
            OSScTask *cur = cur_aud;
            if (cur != NULL && cur == sched.rsp_task) {
                gc_audio_sp_task_start(cur);
                complete_task(cur);
            }
            pp_snd_audio_frame();   /* the only frame callback the game installs (snd_audio_frame) */
        }
        clock = clock + tick_len;
        if (clock > 14400.0f)
            clock = clock - 14400.0f;
        break;
    }
    case NAT_SCHED_MSG_PRENMI:
        pp_snd_pre_nmi();   /* controller_rumble_thunk */
        break;
    }
    return type;
}

/* AI thread (hw_ai_thread) loop body for one OS_EVENT_AI message */
s32 gc_audio_ai_step(void)
{
    OSMesg message = NULL;
    u8 m;
    nat_post_event(OS_EVENT_AI);   /* the exception handler's post */
    if (osRecvMesg(nat_queue(NAT_Q_AI_EVENT), &message, OS_MESG_NOBLOCK) != 0)
        return -1;
    if (hw.ai_paused != 0)
        return -2;
    m = *(const u8 *)message;
    if (m == 1) {
        u32 nb = hw.ai_buffer_count;
        hw.ai_playing_index = (u8)pp_rem_s32(hw.ai_playing_index + 1, (s32)nb);
        osAiSetNextBuffer(nat_map_host(ai_buffers[hw.ai_playing_index].ptr), 768);
    }
    return m;
}

/* DMA-list thread (dma_thread_main, queue NAT_Q_DMA): the loop body for
 * every message waiting on its queue (dma_thread_main.c's pp_dma_message_handle: start the next PI request of the list;
 * when the list is done, mark it idle and jam a message to the list's own completion queue).
 * MusyX streams its sample-cache lines and codebooks through this list (dma_list_start starts the first request). */
s32 gc_dma_thread_step(void)
{
    s32 n = 0;
    while (osRecvMesg(nat_queue(NAT_Q_DMA), NULL, OS_MESG_NOBLOCK) == 0) {
        pp_dma_message_handle();
        n++;
    }
    return n;
}

/* ---- sound-command thread (sound_cmd_thread, thread 10, pri 10) ----------
 * The game-side sound API takes the command lock, fills a
 * block from the 128-entry pool (snd_cmd_alloc) and posts it to the thread's queue (NAT_Q_SND_CMD, nat_snd_cmd_send). The
 * thread frees the block (busy byte +3 = 0) after the command ran. On the N64 it outranks every
 * sender (game 5, gfx list 6, sim 7, audio 9), so it takes the block the moment it is posted
 * and runs the command the moment the sender gives the lock back. A host that never runs it
 * exhausts the pool after 128 commands: snd_cmd_alloc returns NULL and the sender's
 * Msg.type store goes to address 0x2 (the app's "handle 0x2" faults).
 *
 * Host model (snapshot path, single host thread): gc_sound_cmd_attach() sets the two hooks of the queue
 * and the lock; after a post to the queue or a give of the lock from anything but the thread itself, the thread
 * runs as it would after that send's context switch: it takes the posted message,
 * and runs it if the lock is free; with the lock held it stays
 * blocked on the lock holding the message until the lock is sent back. */

static OSMesg g_held;                     /* message the thread received, waiting for the lock */
static int g_have_held;                   /* g_held is set (a NULL message is a message too) */
static int g_in_thread, g_sched;          /* the thread is running / the host scheduler posts */
static long g_cmds;

/* the sound command lock is the host queue of game/native/nat_host.c */
extern void (*nat_snd_lock_given_hook)(void);
int nat_snd_lock_is_free(void);
static int lock_free(void) { return nat_snd_lock_is_free(); }

s32 gc_sound_cmd_post_retrace(void)
{
    return osSendMesg(nat_queue(NAT_Q_SND_CMD), (OSMesg)&retrace_message, OS_MESG_NOBLOCK);
}

s32 gc_sound_cmd_step(void)
{
    OSMesg message = NULL;
    s16 type;
    if (g_in_thread)
        return -1;
    if (!g_have_held) {
        if (osRecvMesg(nat_queue(NAT_Q_SND_CMD), &message, OS_MESG_NOBLOCK) != 0)
            return -1;
        g_held = message;
        g_have_held = 1;
    }
    message = g_held;
    type = message != NULL ? ((const NatSchedMsg *)message)->type : 0;
    if (type != NAT_SCHED_MSG_RETRACE && !lock_free())
        return -3;                        /* blocked on the lock, message held */
    g_have_held = 0;
    g_held = NULL;
    g_in_thread = 1;
    musyx_sound_cmd_handle(message);
    g_in_thread = 0;
    if (type != NAT_SCHED_MSG_RETRACE) {
        g_cmds++;
        return 2;
    }
    return 1;
}

s32 gc_sound_cmd_drain(void)
{
    s32 n = 0, r;
    while ((r = gc_sound_cmd_step()) != -1 && r != -3)
        n++;
    return n;
}

long gc_sound_cmd_count(void) { return g_cmds; }

/* a command was posted to the queue (nat_snd_cmd_posted_hook): the thread runs as after a send to its queue */
static void after_cmd_post(void)
{
    if (g_in_thread || g_sched)
        return;
    gc_sound_cmd_drain();
}
/* the sound lock was given back (nat_snd_lock_given_hook): the thread runs as after a send to the lock queue */
static void after_lock_give(void)
{
    if (g_in_thread || g_sched)
        return;
    gc_sound_cmd_drain();
}

void gc_sound_cmd_attach(void)
{
    nat_snd_cmd_posted_hook = after_cmd_post;
    nat_snd_lock_given_hook = after_lock_give;
}

/* One VI frame of the audio side, in the order the N64's thread priorities give (scheduler >
 * DMA list = sound-command thread > audio thread; the AI interrupts arrive at the DAC rate):
 * see audio_thread.h. */
static double g_ai_acc;

void gc_audio_vi_reset(void)
{
    g_ai_acc = 0;
    g_held = NULL;
    g_have_held = 0;
    g_in_thread = 0;
    g_sched = 0;
}

s32 gc_audio_vi_tick(void)
{
    s32 tasks;
    /* host: no thread body is running at a VI tick; a fault guard that longjmp'd out of the
     * sound-command thread's body (gcb.c) must not leave it marked as running */
    g_in_thread = 0;
    g_sched = 0;
    tasks = gc_audio_sched_audio_tasks();          /* a task already posted runs first */
    for (g_ai_acc += GC_AUD_AI_PER_VI; g_ai_acc >= 1.0; g_ai_acc -= 1.0)
        gc_audio_ai_step();
    g_sched = 1;                                   /* __scHandleRetrace: every client first */
    gc_sound_cmd_post_retrace();
    gc_audio_post_retrace();
    g_sched = 0;
    gc_sound_cmd_drain();                          /* pri 10: per-frame sound update + commands */
    while (gc_audio_thread_step() >= 0)            /* pri 9: MusyX frame callback */
        ;
    gc_dma_thread_step();                           /* PI completions of the frame's requests */
    tasks += gc_audio_sched_audio_tasks();
    return tasks;
}

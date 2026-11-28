/*
 * audio_thread — host drivers for the audio-side threads.
 *
 * Each thread body is the loop body of the game's own thread entry, with the
 * blocking osRecvMesg replaced by a non-blocking receive of the one message the
 * host has just delivered. The queues are the platform queues of service_queues.h, the
 * messages pointers (SchedMsg records, SndCmdSlot commands); the audio clock and
 * the engine state are the model's.
 *
 * gc_audio_vi_tick runs one video frame of the audio side in thread-priority
 * order: the AI buffer-done steps, the retrace messages, the sound-command thread,
 * the audio thread (MusyX frame callback), then the DMA-list thread. An audio task
 * goes through the scheduler (audio_task_submit); its RSP start runs the mixer.
 *
 * ROM: none (C helper)
 */
#include "native/types.h"
#include "audio_thread.h"
#include "native/layout.h"
#include "native/service_queues.h"
void snd_pre_nmi(void);
void snd_audio_frame(void);
void pp_dma_message_handle(void);   /* memory/dma_thread_main.c */
void musyx_sound_cmd_handle(OSMesg msg);   /* sound_cmd_thread.c: the thread's loop body */

/* the scheduler's retrace message (the first s16 of the scheduler record is the kind) */
static const SchedMsg retrace_message = { SCHED_MSG_RETRACE };

s32 gc_audio_post_retrace(void)
{
    return osSendMesg(service_queue(SERVICE_QUEUE_AUDIO_CLIENT), (OSMesg)&retrace_message, OS_MESG_NOBLOCK);
}

s32 gc_audio_thread_step(void)
{
    OSMesg message = NULL;
    s16 type;
    if (osRecvMesg(service_queue(SERVICE_QUEUE_AUDIO_CLIENT), &message, OS_MESG_NOBLOCK) != 0)
        return -1;
    type = ((const SchedMsg *)message)->type;
    switch (type) {
    case SCHED_MSG_RETRACE: {
        if (cb_frame != 0) {
            snd_audio_frame();   /* the only frame callback the game installs (snd_audio_frame) */
        }
        clock = clock + tick_len;
        if (clock > 14400.0f)
            clock = clock - 14400.0f;
        break;
    }
    case SCHED_MSG_PRENMI:
        snd_pre_nmi();
        break;
    }
    return type;
}

/* AI thread (hw_ai_thread) loop body for one OS_EVENT_AI message */
s32 gc_audio_ai_step(void)
{
    OSMesg message = NULL;
    u8 m;
    kernel_post_event(OS_EVENT_AI);   /* the exception handler's post */
    if (osRecvMesg(service_queue(SERVICE_QUEUE_AI_EVENT), &message, OS_MESG_NOBLOCK) != 0)
        return -1;
    if (hw.ai_paused != 0)
        return -2;
    m = *(const u8 *)message;
    if (m == 1) {
        u32 nb = hw.ai_buffer_count;
        hw.ai_playing_index = (u8)pp_rem_s32(hw.ai_playing_index + 1, (s32)nb);
        osAiSetNextBuffer(ai_buffers[hw.ai_playing_index].ptr, 768);
    }
    return m;
}

/* DMA-list thread (dma_thread_main, queue SERVICE_QUEUE_DMA): the loop body for
 * every message waiting on its queue (dma_thread_main.c's pp_dma_message_handle: start the next PI request of the list;
 * when the list is done, mark it idle and jam a message to the list's own completion queue).
 * MusyX streams its sample-cache lines and codebooks through this list (dma_list_start starts the first request). */
s32 gc_dma_thread_step(void)
{
    s32 n = 0;
    while (osRecvMesg(service_queue(SERVICE_QUEUE_DMA), NULL, OS_MESG_NOBLOCK) == 0) {
        pp_dma_message_handle();
        n++;
    }
    return n;
}

/* ---- sound-command thread (sound_cmd_thread, priority 10) ----------
 * The game-side sound API takes the command lock, fills a block from the 128-entry pool (snd_cmd_alloc) and posts it to the thread's
 * queue (SERVICE_QUEUE_SND_CMD, snd_cmd_send). The thread frees the block after the command ran. It outranks every sender (game 5, gfx list 6,
 * sim 7, audio 9), so it takes the block the moment it is posted and runs the command the moment the sender gives the lock back. A host
 * that never runs it exhausts the pool after 128 commands: snd_cmd_alloc returns NULL and the sender writes through it.
 *
 * Host model (snapshot path, single host thread): gc_sound_cmd_attach() sets the two hooks of the queue
 * and the lock; after a post to the queue or a give of the lock from anything but the thread itself, the thread
 * runs as it would after that send's context switch: it takes the posted message,
 * and runs it if the lock is free; with the lock held it stays
 * blocked on the lock holding the message until the lock is sent back. */

static OSMesg g_held;                     /* message the thread received, waiting for the lock */
static int g_have_held;                   /* g_held is set (a NULL message is a message too) */
static int g_in_thread, g_sched;          /* the thread is running / the host scheduler posts */

/* the sound command lock is the host queue of game/native/host.c */
extern void (*snd_mutex_given_hook)(void);
int snd_mutex_is_free(void);
static int lock_free(void) { return snd_mutex_is_free(); }

s32 gc_sound_cmd_post_retrace(void)
{
    return osSendMesg(service_queue(SERVICE_QUEUE_SND_CMD), (OSMesg)&retrace_message, OS_MESG_NOBLOCK);
}

s32 gc_sound_cmd_step(void)
{
    OSMesg message = NULL;
    s16 type;
    if (g_in_thread)
        return -1;
    if (!g_have_held) {
        if (osRecvMesg(service_queue(SERVICE_QUEUE_SND_CMD), &message, OS_MESG_NOBLOCK) != 0)
            return -1;
        g_held = message;
        g_have_held = 1;
    }
    message = g_held;
    type = message != NULL ? ((const SchedMsg *)message)->type : 0;
    if (type != SCHED_MSG_RETRACE && !lock_free())
        return -3;                        /* blocked on the lock, message held */
    g_have_held = 0;
    g_held = NULL;
    g_in_thread = 1;
    musyx_sound_cmd_handle(message);
    g_in_thread = 0;
    return type != SCHED_MSG_RETRACE ? 2 : 1;
}

s32 gc_sound_cmd_drain(void)
{
    s32 n = 0, r;
    while ((r = gc_sound_cmd_step()) != -1 && r != -3)
        n++;
    return n;
}

/* a command was posted to the queue (snd_cmd_posted_hook): the thread runs as after a send to its queue */
static void after_cmd_post(void)
{
    if (g_in_thread || g_sched)
        return;
    gc_sound_cmd_drain();
}
/* the sound lock was given back (snd_mutex_given_hook): the thread runs as after a send to the lock queue */
static void after_lock_give(void)
{
    if (g_in_thread || g_sched)
        return;
    gc_sound_cmd_drain();
}

void gc_sound_cmd_attach(void)
{
    snd_cmd_posted_hook = after_cmd_post;
    snd_mutex_given_hook = after_lock_give;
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
    tasks = (s32)audio_task_total();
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
    return (s32)audio_task_total() - tasks;          /* the audio tasks the scheduler ran this frame */
}

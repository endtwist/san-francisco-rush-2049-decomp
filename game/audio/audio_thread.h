/*
 * audio_thread.h — host drivers for the game's audio threads and the RSP stage
 * of the MusyX audio task.
 *
 * The N64 runs the audio path on several threads; the game code is unchanged
 * and the host only delivers the messages a thread would block for (one
 * message per call, single-threaded). Queues are the platform queues of
 * native/nat_queues.h, messages are pointers:
 *
 *   audio thread  audio_thread_main (queue NAT_Q_AUDIO_CLIENT, scheduler
 *                 client): on the scheduler's retrace message it calls the
 *                 MusyX frame callback (snd_audio_frame:
 *                 sequencer, voices, SFD build, task hand-off) and advances
 *                 the clock f32 by the tick length; on the pre-NMI
 *                 message (type 4) it runs the pre-NMI wrapper.
 *                                           -> gc_audio_thread_step()
 *   AI thread     hw_ai_thread (queue NAT_Q_AI_EVENT, OS_EVENT_AI): on every AI
 *                 "buffer done" it advances the playing buffer index
 *                 and queues the next one with osAiSetNextBuffer.
 *                                           -> gc_audio_ai_step()
 *   DMA list      dma_thread_main (queue NAT_Q_DMA): on each
 *                 PI completion it starts the next request of the list the
 *                 engine queued with dma_list_start (sample-cache lines,
 *                 codebooks).               -> gc_dma_thread_step()
 *   scheduler     posts the audio OSScTask to the RSP (osSpTaskStartGo of type 2: the
 *                 host mixer, hw_task_rsp_run) and, when the RSP is done, sends the task's
 *                 reply message to its reply queue (boot/boot_sched.c).
 *
 * ROM: none (C helper)
 */
#ifndef GAMECORE_AUDIO_AUDIO_THREAD_H
#define GAMECORE_AUDIO_AUDIO_THREAD_H

#include "../core/core.h"

struct OSScTask;   /* native/types.h: a scheduler task record */

#ifdef __cplusplus
extern "C" {
#endif

/* Post the scheduler's retrace message to the audio thread's queue (what __scHandleRetrace
 * does for every client). Returns the osSendMesg result (0, or -1 if the queue is full). */
s32 gc_audio_post_retrace(void);

/* Run the audio thread until it would block again: one message from its queue, handled as
 * the decompiled loop body does. Returns the message type handled, or -1 (queue empty). */
s32 gc_audio_thread_step(void);

/* Post OS_EVENT_AI (the AI interface's "buffer done" interrupt) and run the AI thread for
 * that one message. Returns the message byte handled, -1 if none, -2 if the thread is
 * paused (hw.ai_paused). */
s32 gc_audio_ai_step(void);

/* Synthesise `nsfd` SFD blocks at the physical address `data` of the emulated memory through the mixer; returns the frames queued. */
s32 gc_audio_submit_sfd(u32 data, u32 nsfd);

/* DMA-list thread (dma_thread_main): handle every message waiting on its
 * queue (one PI request completion each: start the next request of the list, or finish the
 * list and jam its completion message). The host PI completes synchronously, so a list the
 * MusyX engine queued in this frame's callback (sample-cache lines, codebooks) is drained by
 * one call. Returns the messages handled. */
s32 gc_dma_thread_step(void);

/* Sound-command thread sound_cmd_thread (priority 10; queue NAT_Q_SND_CMD, the sound command lock,
 * block pool snd_cmd_pool x 128). It is a scheduler client too: a retrace message runs
 * the per-frame sound update sound_frame_update; a command block runs under the lock and is freed.
 * gc_sound_cmd_post_retrace  post the scheduler's retrace message to the queue.
 * gc_sound_cmd_step          the thread for one message (its decompiled loop body,
 *                            musyx_sound_cmd_handle): returns 1 (retrace: s16 type 1), 2 (a
 *                            command block: s16 -1), -1 when the queue is empty, -3 when it holds a
 *                            command and the lock is taken
 *                            (it keeps the message, as the ROM thread blocked on the lock does).
 * gc_sound_cmd_drain         steps until it would block; returns the messages handled.
 * gc_sound_cmd_attach        snapshot path only (no threads): sets the hooks of nat_snd_cmd_send and
 *                            of the sound lock so that a post to the queue or a give of the lock runs the
 *                            thread right after it, as its priority (10, above every sender)
 *                            makes the N64 do. Not for boot_run (real threads). */
s32 gc_sound_cmd_post_retrace(void);
s32 gc_sound_cmd_step(void);
s32 gc_sound_cmd_drain(void);
void gc_sound_cmd_attach(void);

/* AI "buffer done" interrupts per 60 Hz VI frame: 22047 Hz DAC / 192 frames per buffer. */
#define GC_AUD_AI_PER_VI (22047.0 / 192.0 / 60.0)

/* The whole audio side for one VI frame (what the app calls once per 60 Hz tick):
 *   gc_audio_ai_step x the AI interrupts due (fractional carry, GC_AUD_AI_PER_VI),
 *   retrace to the sound-command thread and to the audio thread (the scheduler's clients),
 *   gc_sound_cmd_drain (pri 10: per-frame sound update sound_frame_update + queued commands),
 *   gc_audio_thread_step until the queue is empty (pri 9: MusyX frame callback),
 *   gc_dma_thread_step.
 * Returns the audio tasks the scheduler ran in the frame. */
s32 gc_audio_vi_tick(void);

/* Restart gc_audio_vi_tick's host state: the fractional AI-interrupt carry and the sound-command
 * thread's held message. Call after loading a start image (the N64 state starts over there), so
 * runs from one image are identical within a process. */
void gc_audio_vi_reset(void);

#ifdef __cplusplus
}
#endif
#endif

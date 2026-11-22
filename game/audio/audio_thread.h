/*
 * audio_thread.h — host drivers for the game's audio threads and the RSP stage
 * of the MusyX audio task.
 *
 * The N64 runs the audio path on several threads; the game code is unchanged
 * and the host only delivers the messages a thread would block for (one
 * message per call, single-threaded):
 *
 *   audio thread  audio_thread_main 0x8008AA40 (queue 0x80152788, scheduler
 *                 client): on the scheduler's retrace message it calls the
 *                 MusyX frame callback *0x8011EAA8 (snd_audio_frame:
 *                 sequencer, voices, SFD build, task hand-off) and advances
 *                 the clock f32 0x80152748 by f32 0x8002AFB8; on the pre-NMI
 *                 message (type 4) it runs the pre-NMI wrapper.
 *                                           -> gc_audio_thread_step()
 *   AI thread     hw_ai_thread (queue 0x800381F8, OS_EVENT_AI): on every AI
 *                 "buffer done" it advances the playing buffer u8 0x80038288
 *                 and queues the next one with osAiSetNextBuffer.
 *                                           -> gc_audio_ai_step()
 *   DMA list      task_complete_signal 0x8008AC74 (queue 0x80153E68): on each
 *                 PI completion it starts the next request of the list the
 *                 engine queued through *0x80038010 (sample-cache lines,
 *                 codebooks).               -> gc_dma_thread_step()
 *   scheduler     posts the audio OSScTask (0x80155238, OSTask at +0x10) to
 *                 the RSP and, when the RSP is done, sends task->msg to
 *                 task->msgQ (0x80152750).
 *                                           -> gc_audio_sp_task_start()
 *
 * gc_audio_sp_task_start() is the RSP: for an M_AUDTASK OSTask it synthesises
 * the task's SFD blocks with the high-level mixer (gc_audio_submit_task). The
 * scheduler's osSpTaskStartGo (0x80007AB4) host binding should call it; until
 * the scheduler thread (__scMain 0x8000063C) runs natively,
 * gc_audio_sched_audio_tasks() takes the audio tasks the game posted to the
 * scheduler's task queue (sc + 0x78) and completes them the way __scExec and
 * __scTaskComplete do.
 *
 * ROM: none (C helper)
 */
#ifndef GAMECORE_AUDIO_AUDIO_THREAD_H
#define GAMECORE_AUDIO_AUDIO_THREAD_H

#include "../core/core.h"

#ifdef __cplusplus
extern "C" {
#endif

#define GC_AUD_THREAD_QUEUE   0x80152788u   /* audio thread's client queue (8 msgs)        */
#define GC_AUD_SCHED          0x8002E8E8u   /* OSSched; retrace message = the sched itself */
#define GC_AUD_AI_QUEUE       0x800381F8u   /* AI thread's event queue                     */
#define GC_AUD_SCTASK         0x80155238u   /* the audio OSScTask (OSTask at +0x10)        */
#define GC_DMA_THREAD_QUEUE   0x80153E68u   /* DMA-list thread's completion queue          */

/* Post the scheduler's retrace message to the audio thread's queue (what __scHandleRetrace
 * does for every client). Returns the osSendMesg result (0, or -1 if the queue is full). */
s32 gc_audio_post_retrace(void);

/* Run the audio thread until it would block again: one message from its queue, handled as
 * the decompiled loop body does. Returns the message type handled, or -1 (queue empty). */
s32 gc_audio_thread_step(void);

/* Post OS_EVENT_AI (the AI interface's "buffer done" interrupt) and run the AI thread for
 * that one message. Returns the message byte handled, -1 if none, -2 if the thread is
 * paused (u8 0x80038291). */
s32 gc_audio_ai_step(void);

/* RSP stage: if the OSTask at task_vaddr is an audio task (type 2), synthesise it through
 * the mixer (data_ptr +0x30, data_size +0x34 = SFD count) and return the frames queued;
 * otherwise return -1 (not handled). */
s32 gc_audio_sp_task_start(u32 task_vaddr);

/* Synthesise `nsfd` SFD blocks at the physical address `data` of the emulated memory through the mixer; returns the frames queued. */
s32 gc_audio_submit_sfd(u32 data, u32 nsfd);

/* Scaffolding until the scheduler thread runs natively: drain the scheduler task queue
 * (sc + 0x78) and the matching wake-up (0x29E on sc + 0x40); run every audio task through
 * gc_audio_sp_task_start and send its done message (task +0x54 to task +0x50). Non-audio
 * tasks are left alone (re-queued). Returns the number of audio tasks run. */
s32 gc_audio_sched_audio_tasks(void);

/* DMA-list thread (task_complete_signal 0x8008AC74): handle every message waiting on its
 * queue (one PI request completion each: start the next request of the list, or finish the
 * list and jam its completion message). The host PI completes synchronously, so a list the
 * MusyX engine queued in this frame's callback (sample-cache lines, codebooks) is drained by
 * one call. Returns the messages handled. */
s32 gc_dma_thread_step(void);

/* Sound-command thread sound_cmd_thread (thread 10, pri 10; queue CMDQ 0x801427A8, command lock
 * 0x80142728, block pool 0x80142DD8 x 128). It is a scheduler client too: a retrace message runs
 * the per-frame sound update sound_frame_update; a command block runs under the lock and is freed.
 * gc_sound_cmd_post_retrace  post the scheduler's retrace message to CMDQ.
 * gc_sound_cmd_step          the thread for one message (its decompiled loop body,
 *                            musyx_sound_cmd_handle): returns 1 (retrace: s16 type 1), 2 (a
 *                            command block: s16 -1), -1 when CMDQ is empty, -3 when it holds a
 *                            command and the lock is taken
 *                            (it keeps the message, as the ROM thread blocked on the lock does).
 * gc_sound_cmd_drain         steps until it would block; returns the messages handled.
 * gc_sound_cmd_attach        snapshot path only (no threads): wraps osSendMesg 0x800075E0 /
 *                            osJamMesg 0x80007440 so that a send to CMDQ or to the lock runs the
 *                            thread right after it, as its priority (10, above every sender)
 *                            makes the N64 do. Not for boot_run (real threads).
 * gc_sound_cmd_count         commands handled since process start. */
s32 gc_sound_cmd_post_retrace(void);
s32 gc_sound_cmd_step(void);
s32 gc_sound_cmd_drain(void);
void gc_sound_cmd_attach(void);
long gc_sound_cmd_count(void);

/* AI "buffer done" interrupts per 60 Hz VI frame: 22047 Hz DAC / 192 frames per buffer. */
#define GC_AUD_AI_PER_VI (22047.0 / 192.0 / 60.0)

/* The whole audio side for one VI frame (what the app calls once per 60 Hz tick):
 *   gc_audio_sched_audio_tasks (an audio task the scheduler holds runs first),
 *   gc_audio_ai_step x the AI interrupts due (fractional carry, GC_AUD_AI_PER_VI),
 *   retrace to the sound-command thread and to the audio thread (the scheduler's clients),
 *   gc_sound_cmd_drain (pri 10: per-frame sound update sound_frame_update + queued commands),
 *   gc_audio_thread_step until the queue is empty (pri 9: MusyX frame callback),
 *   gc_dma_thread_step, gc_audio_sched_audio_tasks (the new task -> mixer -> audio_out ring).
 * Returns the audio tasks synthesised. */
s32 gc_audio_vi_tick(void);

/* Restart gc_audio_vi_tick's host state: the fractional AI-interrupt carry and the sound-command
 * thread's held message. Call after loading a start image (the N64 state starts over there), so
 * runs from one image are identical within a process. */
void gc_audio_vi_reset(void);

/* Host observation hook: called with each audio task's (data_ptr, nsfd) just before
 * synthesis (tools: SFD capture / comparison). NULL = none. */
extern void (*gc_audio_task_hook)(u32 data_ptr, u32 nsfd);

#ifdef __cplusplus
}
#endif
#endif

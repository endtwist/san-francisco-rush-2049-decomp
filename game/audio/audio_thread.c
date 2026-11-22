/*
 * audio_thread — host drivers for the audio-side threads.
 *
 * Each thread body is the loop body of the game's own thread entry, with the
 * blocking osRecvMesg replaced by a non-blocking receive of the one message the
 * host has just delivered. The queues, message layouts, callbacks and the audio
 * clock run on the RDRAM mirror through the ported code.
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
/* host-shell event post (game/runtime/shims); declared here: the gamecore
 * Makefile glob compiles this file without the ported include path */
s32 pp_shim_post_event(u32 e);
#include <stdio.h>
#include "rom_calls.h"
#include "state.h"
void pp_snd_pre_nmi(void);
s32 pp_dma_list_next(void);

#define OS_RECV   0x80007270u   /* osRecvMesg                      (host shim) */
#define OS_SEND   0x800075E0u   /* osSendMesg (symbol name osJamMesg, host shim) */
#define CB_FRAME  0x8011EAA8u   /* audio thread callback (snd_audio_frame)          */
#define CUR_AUD   0x8002AFA0u   /* the audio task the callback must not race      */
#define CLOCK     0x80152748u   /* f32 clock, wraps at 14400                      */
#define CLOCK_INC 0x8002AFB8u   /* f32 increment per retrace                      */

void (*gc_audio_task_hook)(u32 data_ptr, u32 nsfd);

static s32 recv_nb(u32 q, u32 slot)
{
    return rom_osRecvMesg(q, slot, 0);
}

static s32 send_nb(u32 q, u32 msg)
{
    return rom_osSendMesg(q, msg, 0);
}

s32 gc_audio_post_retrace(void)
{
    return send_nb(GC_AUD_THREAD_QUEUE, GC_AUD_SCHED);
}

s32 gc_audio_sp_task_start(u32 t)
{
    u32 data, n;
    if (pp_ld_u32(t + 0x00) != 2)                    /* OSTask.type: M_AUDTASK */
        return -1;
    data = pp_ld_u32(t + 0x30);                      /* data_ptr  = first SFD block */
    n = pp_ld_u32(t + 0x34);                         /* data_size = SFD count       */
    if (gc_audio_task_hook)
        gc_audio_task_hook(data, n);
    return gc_audio_submit_sfd(data, n);
}

/* __scTaskComplete for an audio task: done message, current RSP task cleared (__scHandleRSP) */
static void complete_task(u32 sct)
{
    if (pp_ld_u32(GC_AUD_SCHED + 0x274) == sct)
        pp_st_u32(GC_AUD_SCHED + 0x274, 0);
    send_nb(pp_ld_u32(sct + 0x50), pp_ld_u32(sct + 0x54));
}

s32 gc_audio_sched_audio_tasks(void)
{
    PP_FRAME(fp, 8);
    const u32 tq = GC_AUD_SCHED + 0x78, iq = GC_AUD_SCHED + 0x40;
    s32 n = (s32)pp_ld_u32(tq + 8), ran = 0, i;
    for (i = 0; i < n; i++) {
        u32 m;
        if (recv_nb(tq, fp) != 0)
            break;
        m = pp_ld_u32(fp);
        if (m && pp_ld_u32(m + 0x10) == 2) {
            gc_audio_sp_task_start(m + 0x10);
            complete_task(m);
            ran++;
            {   /* consume the matching wake-up 0x29E, keep every other message in order */
                s32 k = (s32)pp_ld_u32(iq + 8), j, taken = 0;
                for (j = 0; j < k; j++) {
                    if (recv_nb(iq, fp) != 0) break;
                    if (!taken && pp_ld_u32(fp) == 0x29Eu) { taken = 1; continue; }
                    send_nb(iq, pp_ld_u32(fp));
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
    PP_FRAME(fp, 8);
    s16 type;
    if (recv_nb(GC_AUD_THREAD_QUEUE, fp) != 0)
        return -1;
    type = pp_ld_s16(pp_ld_u32(fp));
    switch (type) {
    case 1: {
        u32 cb = LD(g_cb_frame);
        if (cb != 0) {
            /* ROM: spin while the scheduler's current RSP task is the audio task. On the host
             * the RSP stage is synchronous, so a task still current here is one a dump caught
             * in flight: finish it (RSP stage + __scTaskComplete) instead of spinning. */
            u32 cur = LD(cur_aud);
            if (cur != 0 && cur == pp_ld_u32(GC_AUD_SCHED + 0x274)) {
                gc_audio_sp_task_start(cur + 0x10);
                complete_task(cur);
            }
            pp_call_v(cb, "i", "audio frame callback", 1, pp_ai(cb));
        }
        ST(st_clock, LD(st_clock) + LD(g_tick_len));
        if (LD(st_clock) > 14400.0f)
            ST(st_clock, LD(st_clock) - 14400.0f);
        break;
    }
    case 4:
        pp_snd_pre_nmi();   /* controller_rumble_thunk */
        break;
    }
    return type;
}

/* AI thread (hw_ai_thread) loop body for one OS_EVENT_AI message */
s32 gc_audio_ai_step(void)
{
    PP_FRAME(fp, 8);
    u8 m;
    pp_shim_post_event(6);   /* OS_EVENT_AI: the exception handler's post (shims) */
    if (recv_nb(GC_AUD_AI_QUEUE, fp) != 0)
        return -1;
    if (LD(g_hw.ai_paused) != 0)
        return -2;
    m = pp_ld_u8(pp_ld_u32(fp));
    if (m == 1) {
        u32 nb = LD(g_hw.ai_buffer_count);
        ST(g_hw.ai_playing_index, (u8)pp_rem_s32(LD(g_hw.ai_playing_index) + 1, (s32)nb));
        osAiSetNextBuffer(LD(ai_buffers, LD(g_hw.ai_playing_index), ptr), 768);
    }
    return m;
}

/* DMA-list thread (task_complete_signal 0x8008AC74, queue 0x80153E68): the loop body for
 * every message waiting on its queue — start the next PI request of the list (dma_list_next);
 * when the list is done, mark it idle and jam a message to the list's own completion queue.
 * MusyX streams its sample-cache lines and codebooks through this list (callback *0x80038010
 * = dma_list_start 0x8010FD1C, which starts the first request). */
s32 gc_dma_thread_step(void)
{
    s32 n = 0;
    while (recv_nb(GC_DMA_THREAD_QUEUE, 0) == 0) {
        if (pp_dma_list_next() == 0) {
            pp_st_s8(0x80153F10u, 0);
            rom_osSendMesg(pp_ld_u32(0x80153F10u + 12), 0, 1);
        }
        n++;
    }
    return n;
}

/* ---- sound-command thread (sound_cmd_thread, thread 10, pri 10) ----------
 * The game-side sound API (client_sync 0x80091E5C, 0x80091F34, entity_transform_calc 0x80091CA4,
 * the engine-sound sync 0x800E0050, the menus ...) takes the command lock 0x80142728, fills a
 * block from the 128-entry pool 0x80142DD8 (snd_cmd_alloc) and posts it to CMDQ 0x801427A8. The
 * thread frees the block (busy byte +3 = 0) after the command ran. On the N64 it outranks every
 * sender (game 5, gfx list 6, sim 7, audio 9), so it takes the block the moment it is posted
 * and runs the command the moment the sender gives the lock back. A host that never runs it
 * exhausts the pool after 128 commands: snd_cmd_alloc returns NULL and the sender's
 * Msg.type store goes to address 0x2 (the app's "handle 0x2" faults).
 *
 * Host model (snapshot path, single host thread): gc_sound_cmd_attach() wraps the two queue
 * sends; after a send to CMDQ or to the lock from anything but the thread itself, the thread
 * runs as it would after that send's context switch: it takes the posted message (its receive
 * slot sp+0xC4 = g_held), and runs it if the lock is free; with the lock held it stays
 * blocked on the lock holding the message until the lock is sent back. */
#define SND_CMDQ    0x801427A8u
void musyx_sound_cmd_handle(u32 msg);     /* the thread's loop body */

static u32 g_held;                        /* message the thread received, waiting for the lock */
static int g_in_thread, g_sched;          /* the thread is running / the host scheduler posts */
static long g_cmds;

/* the sound command lock is the host queue of game/native/nat_host.c (declared here: this file includes the emulated state header, which the native headers do not mix with) */
extern void (*nat_snd_lock_given_hook)(void);
int nat_snd_lock_is_free(void);
static int lock_free(void) { return nat_snd_lock_is_free(); }

s32 gc_sound_cmd_post_retrace(void)
{
    return send_nb(SND_CMDQ, GC_AUD_SCHED);
}

s32 gc_sound_cmd_step(void)
{
    PP_FRAME(fp, 8);
    u32 msg;
    s16 type;
    if (g_in_thread)
        return -1;
    if (g_held == 0) {
        if (recv_nb(SND_CMDQ, fp) != 0)
            return -1;
        g_held = pp_ld_u32(fp);
    }
    msg = g_held;
    type = pp_ld_s16(msg);
    if (type != 1 && !lock_free())
        return -3;                        /* blocked on the lock, message held */
    g_held = 0;
    g_in_thread = 1;
    musyx_sound_cmd_handle(msg);
    g_in_thread = 0;
    if (type != 1) {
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

/* the send wrappers (0x800075E0 append, 0x80007440 jam): the original entry, then the thread */
static const PPPortInfo *g_prev_send, *g_prev_jam;
static PPRet chain(const PPPortInfo *p, u32 addr, const char *label, const PPArg *a)
{
    if (p)
        return pp_run_port(p, a);
    return pp_unported_call(addr, "iii", label, 3, a);
}
static void after_send(u32 mq, s32 rc)
{
    if (rc != 0 || g_in_thread || g_sched)
        return;
    if (mq == SND_CMDQ)
        gc_sound_cmd_drain();
}
/* the sound lock was given back (nat_snd_lock_given_hook): the thread runs as after a send to the lock queue */
static void after_lock_give(void)
{
    if (g_in_thread || g_sched)
        return;
    gc_sound_cmd_drain();
}
static PPRet w_send(const PPArg *a)
{
    PPRet r = chain(g_prev_send, 0x800075E0u, "osSendMesg", a);
    after_send(a[0].v.i, (s32)r.i);
    return r;
}
static PPRet w_jam(const PPArg *a)
{
    PPRet r = chain(g_prev_jam, 0x80007440u, "osJamMesg", a);
    after_send(a[0].v.i, (s32)r.i);
    return r;
}
static const PPPortInfo i_w_send = { "osSendMesg(+sound thread)", 0x800075E0u, "iii", 'i', 32, w_send, 'h' };
static const PPPortInfo i_w_jam = { "osJamMesg(+sound thread)", 0x80007440u, "iii", 'i', 32, w_jam, 'h' };

void gc_sound_cmd_attach(void)
{
    if (pp_lookup_hand(0x800075E0u) == &i_w_send)
        return;
    g_prev_send = pp_lookup(0x800075E0u);
    g_prev_jam = pp_lookup(0x80007440u);
    pp_hand_add(&i_w_send);
    pp_hand_add(&i_w_jam);
    nat_snd_lock_given_hook = after_lock_give;
}

/* One VI frame of the audio side, in the order the N64's thread priorities give (scheduler >
 * DMA list = sound-command thread > audio thread; the AI interrupts arrive at the DAC rate):
 * see audio_thread.h. */
static double g_ai_acc;

void gc_audio_vi_reset(void)
{
    g_ai_acc = 0;
    g_held = 0;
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

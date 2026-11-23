/*
 * frame_event_dispatch — handles one scheduler event message.
 *
 * Receives a message from the queue at 0x8002ECF8 and switches on its type. Type 4 (reset) runs snd_pre_nmi, apply_display_mode, blanks
 * the video output, clears running and pak.active, runs rumble_init_all and then loops forever. Type 1 (retrace) checks that the current
 * and next frame buffers are the same and that the three pending flags (game_update_active, frame_begun, gGameStateFlag) are clear; if so it
 * runs gfx_frame_begin, marks the frame current, posts to the queue at 0x8002ECC0 and counts in frame_begin_retraces. Type 2750 clears the render
 * flag (gGameStateFlag), runs frame_task_submit, toggles frameidx and increments frame_events_pending. Type 2 toggles bit 0 of
 * hud_word_table[6].second and decrements frame_events_pending.
 *
 * Native: the receive is osRecvMesg on the frame request queue (the message is the scheduler's record or a NatFrameMsg, of which only the s16 type
 * is read); the sends, the video interface calls and the flags are direct calls and typed globals.
 *
 * ROM: 0x800EE5DC (464 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_hw.h"
#include "native/nat_queues.h"
#include "rom_calls.h"

void frame_event_dispatch(void);
void frame_task_submit(void);
void pp_snd_pre_nmi(void);
void pp_rumble_init_all(void);
void pp_gfx_frame_begin(void);
void apply_display_mode_port(void);   /* frontend/fe10_ptpak.c */

void frame_event_dispatch(void)
{
    OSMesg msg = NULL;
    u32 framebuffer;

    osRecvMesg(nat_queue(NAT_Q_FRAME_REQUEST), &msg, OS_MESG_BLOCK);
    switch (((const NatSchedMsg *)msg)->type) {          /* EventMessage.type: the halfword at +0 */
    case 4:
        pp_snd_pre_nmi();
        apply_display_mode_port();
        osViBlack(1);
        running = 0;
        pp_rumble_init_all();
        pak.active = 0;
        for (;;) {
        }
    case 1:
        framebuffer = osViGetCurrentFramebuffer();
        if (osViGetNextFramebuffer() == framebuffer && !game_update_active.flag && !frame_begun.flag && !gGameStateFlag
            && sched.retrace_count != frame_ticks && frame_events_pending < 2) {
            frame_begin_retraces = 0;
            pp_gfx_frame_begin();
            frame_begun.flag = 1;
            osSendMesg(nat_queue(NAT_Q_FRAME_REPLY), &gSyncMagic, OS_MESG_BLOCK);   /* gSyncMagic: the message posted when a frame can start */
        }
        frame_begin_retraces = frame_begin_retraces + 1;
        break;
    case 2750:
        gGameStateFlag = 0;
        frame_task_submit();
        frameidx = (s8)(frameidx ^ 1);
        frame_events_pending = frame_events_pending + 1;
        break;
    case 2:
        hud_word_table[6].second = hud_word_table[6].second ^ 1;
        frame_events_pending = frame_events_pending - 1;
        break;
    }
}

PPRet pp_thunk_frame_event_dispatch(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    frame_event_dispatch();
    return r;
}
const PPPortInfo pp_info_frame_event_dispatch = { "frame_event_dispatch", 0x800EE5DCu, "", 'v', 32, pp_thunk_frame_event_dispatch, 'g' };

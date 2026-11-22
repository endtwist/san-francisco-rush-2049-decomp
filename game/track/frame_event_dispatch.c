/*
 * frame_event_dispatch — handles one scheduler event message.
 *
 * Receives a message from the queue at 0x8002ECF8 and switches on its type. Type 4 (reset) runs snd_pre_nmi, apply_display_mode, blanks
 * the video output, clears running and pak.active, runs rumble_init_all and then loops forever. Type 1 (retrace) checks that the current
 * and next frame buffers are the same and that the three pending flags (unk_80035471, unk_80035470, gGameStateFlag) are clear; if so it
 * runs gfx_frame_begin, marks the frame current, posts to the queue at 0x8002ECC0 and counts in unk_80151AE0. Type 2750 clears the render
 * flag (gGameStateFlag), runs frame_task_submit, toggles frameidx and increments frame_events_pending. Type 2 toggles bit 0 of
 * arr_80116198[6].unk_4 and decrements frame_events_pending.
 *
 * Native: the libultra services (receive, send, retrace video) and apply_display_mode still go through the registry (no C definition yet: platform objects of the scheduler queues); the receive (osRecvMesg writes the message pointer into a word of the caller's frame, which
 * is read back; the message is the scheduler's record, of which only the s16 type is read); the flags are the typed globals.
 *
 * ROM: 0x800EE5DC (464 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_args.h"
#include "native/nat_track_b5.h"
#include "rom_calls.h"

#undef frame_event_dispatch /* rom_calls.h: the registry call macro of this function */
#undef frame_task_submit    /* the function itself is called */

#define EVENT_QUEUE 0x8002ECF8u           /* gRetraceMesgQueue: the scheduler's messages */
#define FRAME_DONE_QUEUE 0x8002ECC0u      /* gEventMesgQueue */
#define SYNC_MAGIC 0x80142D90u            /* gSyncMagic: the message posted when a frame can start */

void frame_event_dispatch(void);
void frame_task_submit(void);
void pp_snd_pre_nmi(void);
void pp_rumble_init_all(void);
void pp_gfx_frame_begin(void);

void frame_event_dispatch(void)
{
    u32 fp = nt_frame_base(8);            /* where the original kept the received message pointer */
    u32 msg;
    u32 framebuffer;

    nat_st_u32(fp + 0, 0);
    rom_osRecvMesg(EVENT_QUEUE, fp + 0, 1);
    msg = nat_ld_u32(fp + 0);
    switch ((s32)(s16)(nat_peek_u32(msg) >> 16)) {          /* EventMessage.type: the halfword at +0 */
    case 4:
        pp_snd_pre_nmi();
        apply_display_mode();
        osViBlack(1);
        running = 0;
        pp_rumble_init_all();
        pak.active = 0;
        for (;;) {
        }
    case 1:
        framebuffer = osViGetCurrentFramebuffer();
        if (osViGetNextFramebuffer() == framebuffer && !unk_80035471.unk_0_0_ && !unk_80035470.unk_0_0 && !gGameStateFlag
            && sched.retrace_count != ticks_02EB98 && frame_events_pending < 2) {
            unk_80151AE0 = 0;
            pp_gfx_frame_begin();
            unk_80035470.unk_0_0 = 1;
            rom_osSendMesg(FRAME_DONE_QUEUE, SYNC_MAGIC, 1);
        }
        unk_80151AE0 = unk_80151AE0 + 1;
        break;
    case 2750:
        gGameStateFlag = 0;
        frame_task_submit();
        frameidx = (s8)(frameidx ^ 1);
        frame_events_pending = frame_events_pending + 1;
        break;
    case 2:
        arr_80116198[6].unk_4 = arr_80116198[6].unk_4 ^ 1;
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

/*
 * frame_submit_and_poll_inputs — one frame step: waits for the display message, then reads the controllers.
 *
 * Sets the flag bytes gGameStateFlag = 1 and game_update_active = 0, posts a message (type 2750) to
 * the display thread's request queue (NAT_Q_FRAME_REQUEST), then waits for a message on its reply queue (NAT_Q_FRAME_REPLY; once
 * without blocking, once blocking) and drains any more. It then sets game_update_active = 1 and
 * frame_begun = 0, copies the word at gfxp to frame_dl_start, calls viUpdateTime,
 * process_inputs and frame_callbacks_run. The state change code calls it three times
 * after entering state 1 to settle the frame timing.
 *
 * dc-direct: process_inputs=input/process_inputs.c, frame_callbacks_run=input/frame_callbacks_run.c
 * ROM: 0x800C9AE0 (256 bytes)
 * Native: the flags are gGameStateFlag, game_update_active.flag and frame_begun.flag; gfxp is the display list cursor gfxp, whose word the
 * original copies into the pointer frame_dl_start. The queues are platform handles (nat_queues.h); the request is a NatFrameMsg local that
 * lives until the reply arrives (the display thread reads it while this thread waits), the reply message is not used.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_queues.h"
#include "rom_calls.h"
#include "boot/boot_vi.h"
#include "modes/modes.h"

#undef process_inputs
#undef frame_callbacks_run

void pp_frame_submit_and_poll_inputs(void);
void process_inputs(void);
void frame_callbacks_run(void);

/* frame_submit_and_poll_inputs @ 0x800C9AE0 */
void pp_frame_submit_and_poll_inputs(void)
{
    NatFrameMsg message;
    OSMesg reply = NULL;

    gGameStateFlag = 1;
    message.type = NAT_FRAME_MSG_REQUEST;
    osSendMesg(nat_queue(NAT_Q_FRAME_REQUEST), &message, OS_MESG_BLOCK);     /* the display thread reads the record while this thread waits for the reply: it lives until then */
    game_update_active.flag = 0;
    (void)osRecvMesg(nat_queue(NAT_Q_FRAME_REPLY), &reply, OS_MESG_NOBLOCK);
    osRecvMesg(nat_queue(NAT_Q_FRAME_REPLY), &reply, OS_MESG_BLOCK);
    while (osRecvMesg(nat_queue(NAT_Q_FRAME_REPLY), &reply, OS_MESG_NOBLOCK) != -1) {
    }
    game_update_active.flag = 1;
    frame_begun.flag = 0;
    frame_dl_start = gfxp;
    viUpdateTime();
    process_inputs();
    frame_callbacks_run();
}

PPRet pp_thunk_frame_submit_and_poll_inputs(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_frame_submit_and_poll_inputs();
    return r;
}
const PPPortInfo pp_info_frame_submit_and_poll_inputs = { "frame_submit_and_poll_inputs", 0x800C9AE0u, "", 'v', 32, pp_thunk_frame_submit_and_poll_inputs, 'g' };

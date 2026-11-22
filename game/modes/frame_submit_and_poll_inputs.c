/*
 * frame_submit_and_poll_inputs — one frame step: waits for the display message, then reads the controllers.
 *
 * Sets the flag bytes 0x80035472 = 1 and 0x80035471 = 0, posts a message (type 2750) to
 * the queue at 0x8002ECF8, then waits for a message on the queue at 0x8002ECC0 (once
 * without blocking, once blocking) and drains any more. It then sets 0x80035471 = 1 and
 * 0x80035470 = 0, copies the word at 0x801497C8 to 0x801497F4, calls viUpdateTime,
 * process_inputs and frame_callbacks_run. The state change code calls it three times
 * after entering state 1 to settle the frame timing.
 *
 * dc-direct: 0x800C997C=input/process_inputs.c, 0x800C9528=input/frame_callbacks_run.c
 * ROM: 0x800C9AE0 (256 bytes)
 * Native: the flags are gGameStateFlag, unk_80035471.unk_0_0 and unk_80035470.unk_0_0; 0x801497C8 is the display list cursor gfxp, whose word the
 * original copies into the u32 unk_801497F4 (the model keeps that word as an N64 address: nat_map_n64). The queues are platform objects outside the
 * state model: osSendMesg / osRecvMesg still take their N64 addresses. The message record and the receive slot are locals given stack addresses for
 * the calls (nat_local_addr).
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_buf.h"
#include "rom_calls.h"

#undef process_inputs
#undef frame_callbacks_run

void pp_frame_submit_and_poll_inputs(void);
void process_inputs(void);
void frame_callbacks_run(void);

typedef struct FrameMessage { s16 type; } FrameMessage;   /* the message record the display thread reads: its type word */

/* frame_submit_and_poll_inputs @ 0x800C9AE0 */
void pp_frame_submit_and_poll_inputs(void)
{
    FrameMessage message;
    u32 reply = 0;
    u32 message_addr;
    u32 reply_addr;

    gGameStateFlag = 1;
    message.type = 2750;
    message_addr = nat_local_addr(&message, sizeof message);
    rom_osSendMesg(0x8002ECF8u, message_addr, 1);     /* the display thread reads the record while this thread waits for the reply: it lives until then */
    unk_80035471.unk_0_0 = 0;
    reply_addr = nat_local_addr(&reply, sizeof reply);
    (void)rom_osRecvMesg(0x8002ECC0u, reply_addr, 0);
    rom_osRecvMesg(0x8002ECC0u, reply_addr, 1);
    while (rom_osRecvMesg(0x8002ECC0u, reply_addr, 0) != -1) {
    }
    nat_local_release(&reply);
    nat_local_release(&message);
    unk_80035471.unk_0_0 = 1;
    unk_80035470.unk_0_0 = 0;
    unk_801497F4 = nat_map_n64(gfxp);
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

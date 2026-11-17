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
 * ROM: 0x800C9AE0 (256 bytes)
 */
#include "pp_rt.h"

void pp_frame_submit_and_poll_inputs(void);

/* frame_submit_and_poll_inputs @ 0x800C9AE0 */
void pp_frame_submit_and_poll_inputs(void)
{
    PP_FRAME(_fp, 40);
    {
        pp_st_u8(0x80035472u, 1);
        pp_st_s16(_fp + 0 + 0 /*.type*/, 2750);
        (s32)pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(0x8002ECF8u), pp_ai(_fp + 0), pp_ai(1));
        pp_st_u8(0x80035471u, 0);
        if ((s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(0x8002ECC0u), pp_ai(_fp + 32), pp_ai(0)) == -1)
            {
            }
        (s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(0x8002ECC0u), pp_ai(_fp + 32), pp_ai(1));
        while ((s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(0x8002ECC0u), pp_ai(_fp + 32), pp_ai(0)) != -1)
            {
            }
        pp_st_u8(0x80035471u, 1);
        pp_st_u8(0x80035470u, 0);
        pp_st_s32(0x801497F4u, pp_ld_s32(0x801497C8u));
        pp_call_v(0x800013F4u, "", "viUpdateTime", 0);
        pp_call_v(0x800C997Cu, "", "process_inputs", 0);
        (s32)pp_call_i(0x800C9528u, "", "frame_callbacks_run", 0);
    }
}

PPRet pp_thunk_frame_submit_and_poll_inputs(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_frame_submit_and_poll_inputs();
    return r;
}
const PPPortInfo pp_info_frame_submit_and_poll_inputs = { "frame_submit_and_poll_inputs", 0x800C9AE0u, "", 'v', 32, pp_thunk_frame_submit_and_poll_inputs, 'g' };

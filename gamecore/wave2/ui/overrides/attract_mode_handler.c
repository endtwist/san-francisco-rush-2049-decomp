/* gamecore/wave2/ui/overrides/attract_mode_handler.c — HAND decompilation (wave-2 ui).
 *   ROM addr : 0x800DC88C   size: 264 bytes
 *   started from: work/game/ai/attract_mode_handler/base.c — an EMPTY body
 *   what it is (historical name): IPA helper of control_settings: draws the title of one
 *     44-byte rectangle record (0x80153FD8 + row*88 + col*44) with camera_auto_follow.
 *     IPA inputs: s5 = row, s6 = col, s7 = string buffer (argmaps / ROM-callee map "s5,s6,s7").
 *   Written instruction by instruction from tools/port2/ui/mipsdis.py attract_mode_handler.
 * validated by the oracle (gamecore/wave2/ui/test.sh). */
#include "pp_rt.h"

void pp_attract_mode_handler(s32 row, s32 col, u32 buf);

#define LOCK 0x801461D0u

void pp_attract_mode_handler(s32 row, s32 col, u32 buf)
{
    u32 r;
    s32 w, h;

    pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(LOCK), pp_ai(0), pp_ai(1));
    pp_call_i(0x800B4200u, "i", "slot_state_setup", 1, pp_ai(11));
    pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai(LOCK), pp_ai(0), pp_ai(0));
    pp_call_v(0x800B74A0u, "i", "dispatch_handler", 1, pp_ai(1));
    r = 0x80153FD8u + (u32)(row * 88) + (u32)(col * 44);
    w = pp_ld_s16(r + 0x1C);
    h = pp_ld_s16(r + 0x1E);
    pp_st_u32(0x80118E20u, 1);
    pp_st_u32(0x80118E24u, 1);
    pp_call_v(0x800BE078u, "iiiiiii", "camera_auto_follow", 7, pp_ai((u32)(s32)(s16)(w / 2 + pp_ld_s16(r + 0x18))),
              pp_ai((u32)(s32)(s16)(h / 2 + pp_ld_s16(r + 0x1A))), pp_ai((u32)w), pp_ai((u32)h),
              pp_ai((u32)-1), pp_ai(0), pp_ai(buf));
    pp_st_u32(0x80118E24u, 3);
    pp_st_u32(0x80118E20u, 0);
}

PPRet pp_thunk_attract_mode_handler(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_attract_mode_handler((s32)a[0].v.i, (s32)a[1].v.i, (u32)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_attract_mode_handler = { "attract_mode_handler", 0x800DC88Cu, "iii", 'v', 32, pp_thunk_attract_mode_handler, 'o' };

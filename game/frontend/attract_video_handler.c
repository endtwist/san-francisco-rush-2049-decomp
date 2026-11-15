/* gamecore/wave2/ui/overrides/attract_video_handler.c — HAND decompilation (wave-2 ui).
 *   ROM addr : 0x800DCDF4   size: 692 bytes
 *   started from: work/game/ai/attract_video_handler/base.c — an EMPTY body (port.py output did
 *     nothing; the oracle showed the ROM writing the slot / text state on every stunt2 capture)
 *   what it is (historical name): IPA helper of control_settings that draws one 44-byte
 *     rectangle record (0x80153FD8 + row*88 + col*44) with its title (camera_auto_follow,
 *     string buffer passed in fp) and two state_utility lines, highlighted by `flag`.
 *     IPA inputs: s5 = flag, s6 = row, s7 = col, fp = string buffer (argmaps / ROM-callee map
 *     "s5,s6,s7,fp"). Same drawing sequence as the wide branch of func_800DD0C0.
 *   Written instruction by instruction from tools/port2/ui/mipsdis.py attract_video_handler.
 * validated by the oracle (gamecore/wave2/ui/test.sh). */
#include "pp_rt.h"

void pp_attract_video_handler(s32 flag, s32 row, s32 col, u32 buf);

#define LOCK 0x801461D0u
#define UI   0x8017A4E0u

static void slot_locked(s32 sel)
{
    pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(LOCK), pp_ai(0), pp_ai(1));
    pp_call_i(0x800B4200u, "i", "slot_state_setup", 1, pp_ai((u32)sel));
    pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai(LOCK), pp_ai(0), pp_ai(0));
}

void pp_attract_video_handler(s32 flag, s32 row, s32 col, u32 buf)
{
    u32 r;
    s32 w, h, n, cx, base;

    pp_call_v(0x800B74A0u, "i", "dispatch_handler", 1, pp_ai(1));
    slot_locked(11);
    r = 0x80153FD8u + (u32)(row * 88) + (u32)(col * 44);
    w = pp_ld_s16(r + 0x1C);
    h = pp_ld_s16(r + 0x1E) - 40;
    pp_st_u32(0x80118E20u, 1);
    pp_st_u32(0x80118E24u, 1);
    pp_call_v(0x800BE078u, "iiiiiii", "camera_auto_follow", 7, pp_ai((u32)(s32)(s16)(w / 2 + pp_ld_s16(r + 0x18))),
              pp_ai((u32)(s32)(s16)(h / 2 + pp_ld_s16(r + 0x1A) + 20)), pp_ai((u32)w), pp_ai((u32)(s32)(s16)h),
              pp_ai((u32)-1), pp_ai(0), pp_ai(buf));
    n = (s32)pp_call_i(0x800B3F50u, "", "object_bytes_sum_global", 0);
    cx = pp_ld_s16(r + 0x1C) / 2 + pp_ld_s16(r + 0x18);
    base = pp_ld_s16(r + 0x1E) + pp_ld_s16(r + 0x1A) - n * 3;
    slot_locked(flag ? 11 : 10);
    pp_call_v(0x800B74A0u, "i", "dispatch_handler", 1, pp_ai(flag ? 1 : 0x16));
    pp_call_v(0x800B71D4u, "iii", "state_utility", 3, pp_ai((u32)(s32)(s16)cx),
              pp_ai((u32)(s32)(s16)(base - (flag ? 0 : 1) + n)), pp_ai(pp_ld_u32(pp_ld_u32(UI + 4) + 0x3B0)));
    slot_locked(flag ? 10 : 11);
    pp_call_v(0x800B74A0u, "i", "dispatch_handler", 1, pp_ai(flag ? 0x16 : 1));
    pp_call_v(0x800B71D4u, "iii", "state_utility", 3, pp_ai((u32)(s32)(s16)cx),
              pp_ai((u32)(s32)(s16)(base - (flag ? 1 : 0))),
              pp_ai(pp_ld_u32(pp_ld_u32(UI + 0x10) + (u32)pp_ld_u16(pp_ld_u32(UI + 0xC) + 0x32) * 4u)));
    pp_st_u32(0x80118E24u, 3);
    pp_st_u32(0x80118E20u, 0);
}

PPRet pp_thunk_attract_video_handler(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_attract_video_handler((s32)a[0].v.i, (s32)a[1].v.i, (s32)a[2].v.i, (u32)a[3].v.i);
    return r;
}
const PPPortInfo pp_info_attract_video_handler = { "attract_video_handler", 0x800DCDF4u, "iiii", 'v', 32, pp_thunk_attract_video_handler, 'o' };

/* gamecore/wave2/ui/overrides/attract_demo_handler.c — HAND decompilation (wave-2 ui).
 *   ROM addr : 0x800DC99C   size: 820 bytes
 *   started from: work/game/ai/attract_demo_handler/base.c — an EMPTY body
 *   what it is (historical name): IPA helper of control_settings: one 44-byte rectangle record
 *     (0x80153FD8 + row*88 + col*44) with its title (camera_auto_follow) and three option lines
 *     (state_utility), each highlighted by its flag (line 3 lit when either flag is set).
 *     IPA inputs: s5 = flag1, s6 = row, s7 = col, fp = flag2; the title buffer and the three
 *     strings are the caller's outgoing stack words sp+8/+12/+16/+20 (argmaps / ROM-callee map
 *     "s5,s6,s7,fp,sp+8,sp+12,sp+16,sp+20").
 *   Written instruction by instruction from tools/port2/ui/mipsdis.py attract_demo_handler.
 * validated by the oracle (gamecore/wave2/ui/test.sh). */
#include "pp_rt.h"

void pp_attract_demo_handler(s32 f1, s32 row, s32 col, s32 f2, u32 buf, u32 str1, u32 str2, u32 str3);

#define LOCK 0x801461D0u

static void slot_locked(s32 sel)
{
    pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(LOCK), pp_ai(0), pp_ai(1));
    pp_call_i(0x800B4200u, "i", "slot_state_setup", 1, pp_ai((u32)sel));
    pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai(LOCK), pp_ai(0), pp_ai(0));
}

void pp_attract_demo_handler(s32 f1, s32 row, s32 col, s32 f2, u32 buf, u32 str1, u32 str2, u32 str3)
{
    u32 r;
    s32 w, h, n, cx, base, any = f1 != 0 || f2 != 0;

    pp_st_u32(0x80118E20u, 1);
    pp_st_u32(0x80118E24u, 1);
    slot_locked(11);
    pp_call_v(0x800B74A0u, "i", "dispatch_handler", 1, pp_ai(1));
    r = 0x80153FD8u + (u32)(row * 88) + (u32)(col * 44);
    w = pp_ld_s16(r + 0x1C);
    h = pp_ld_s16(r + 0x1E) - 40;
    pp_call_v(0x800BE078u, "iiiiiii", "camera_auto_follow", 7, pp_ai((u32)(s32)(s16)(w / 2 + pp_ld_s16(r + 0x18))),
              pp_ai((u32)(s32)(s16)(h / 2 + pp_ld_s16(r + 0x1A) + 20)), pp_ai((u32)w), pp_ai((u32)(s32)(s16)h),
              pp_ai((u32)-1), pp_ai(0), pp_ai(buf));
    n = (s32)pp_call_i(0x800B3F50u, "", "object_bytes_sum_global", 0);
    cx = (s16)(pp_ld_s16(r + 0x1C) / 2 + pp_ld_s16(r + 0x18));
    base = pp_ld_s16(r + 0x1E) + pp_ld_s16(r + 0x1A) - n * 3;
    slot_locked(f1 ? 10 : 11);
    pp_call_v(0x800B74A0u, "i", "dispatch_handler", 1, pp_ai(f1 ? 0x16 : 1));
    pp_call_v(0x800B71D4u, "iii", "state_utility", 3, pp_ai((u32)cx), pp_ai((u32)(s32)(s16)(base - (f1 ? 1 : 0))),
              pp_ai(str1));
    slot_locked(f2 ? 10 : 11);
    pp_call_v(0x800B74A0u, "i", "dispatch_handler", 1, pp_ai(f2 ? 0x16 : 1));
    pp_call_v(0x800B71D4u, "iii", "state_utility", 3, pp_ai((u32)cx),
              pp_ai((u32)(s32)(s16)(base - (f2 ? 1 : 0) + n)), pp_ai(str2));
    slot_locked(any ? 11 : 10);
    pp_call_v(0x800B74A0u, "i", "dispatch_handler", 1, pp_ai(any ? 1 : 0x16));
    pp_call_v(0x800B71D4u, "iii", "state_utility", 3, pp_ai((u32)cx),
              pp_ai((u32)(s32)(s16)(base - (any ? 0 : 1) + n * 2)), pp_ai(str3));
    pp_st_u32(0x80118E24u, 3);
    pp_st_u32(0x80118E20u, 0);
}

PPRet pp_thunk_attract_demo_handler(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_attract_demo_handler((s32)a[0].v.i, (s32)a[1].v.i, (s32)a[2].v.i, (s32)a[3].v.i, (u32)a[4].v.i, (u32)a[5].v.i,
                            (u32)a[6].v.i, (u32)a[7].v.i);
    return r;
}
const PPPortInfo pp_info_attract_demo_handler = { "attract_demo_handler", 0x800DC99Cu, "iiiiiiii", 'v', 32, pp_thunk_attract_demo_handler, 'o' };

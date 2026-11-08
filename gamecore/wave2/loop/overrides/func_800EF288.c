/* OVERRIDE (hand decompilation) — wave2/loop.
 *   function : func_800EF288   ROM addr 0x800EF288   size 808 bytes
 *   source   : written by hand from the ROM disassembly (tools/port2/loop/mdis2.py
 *              func_800EF288); no C existed anywhere.
 *   what     : address-taken draw callback (data refs in game + ovl2): per player
 *              (0x8014A250 + i*0x808) draws the name text twice (shadow + face,
 *              centred with object_manager_update widths) and a one-letter gear
 *              tag ('R' for -1, 'N' for 0, else '0'+gear) via state_utility, between
 *              render_helper(0.0) / render_helper(-1.0); returns 1. a0 is spilled,
 *              never used.
 *   IPA      : slot_state_setup (0x800B4200) takes its argument in $s2.
 * Bar: behavioural identity with the ROM (gamecore/wave2/loop/test.sh oracle). */
#include "pp_rt.h"

static void w2_lock(s32 arg)
{
    pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(0x801461D0u), pp_ai(0), pp_ai(1));
    pp_call_i(0x800B4200u, "i", "slot_state_setup", 1, pp_ai((u32)arg));     /* IPA: $s2 */
    pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(0x801461D0u), pp_ai(0), pp_ai(0));
}

static void w2_text(s32 x, s32 y, u32 str)
{
    pp_call_v(0x800B71D4u, "iii", "state_utility", 3, pp_ai((u32)(s32)(s16)x), pp_ai((u32)(s32)(s16)y), pp_ai(str));
}

static void w2_colour(s32 c) { pp_call_v(0x800B74A0u, "i", "dispatch_handler", 1, pp_ai((u32)c)); }

static s32 w2_width(u32 str)
{
    return (s32)pp_call_i(0x800B3FA4u, "ii", "object_manager_update", 2, pp_ai(str), pp_ai((u32)-1));
}

s32 pp_func_800EF288(s32 arg0);

/* func_800EF288 @ 0x800EF288: hand decompiled (wave2/loop) */
s32 pp_func_800EF288(s32 arg0)
{
    PP_FRAME(_fp, 8);
    (void)arg0;
    pp_call_v(0x800B65B4u, "f", "render_helper", 1, pp_af(0.0f));
    s32 n = pp_ld_s16(0x80151AD0u);
    w2_lock(n == 1 ? 0xA : n == 2 ? 0xB : 0xC);
    s32 np = pp_ld_s16(0x80151AD0u);
    u32 pl = 0x8014A250u;
    for (s32 i = 0; i < np; i++, pl += 0x808) {
        s32 gear = pp_ld_s8(pl + 0x730);
        if (pp_ld_s8(0x80161394u) == 0) continue;
        if (pp_ld_s8(pl + 0xA) != 0) continue;
        if (pp_ld_s8(0x80152907u + (u32)((s32)pp_ld_s16(pl + 0x7C6) * 952)) == 1) continue;
        u32 r = 0x80115BE8u + (u32)(np * 32) + (u32)(i * 8);
        s32 x = (s16)(pp_ld_s32(r - 0x20) - 4);
        s32 y = pp_ld_s16(r - 0x1A);
        w2_colour(0);
        s32 w = w2_width(pp_ld_u32(pp_ld_u32(0x8017A4E4u) + 0x330));
        w2_text(x + 1 - w, y + 1, pp_ld_u32(pp_ld_u32(0x8017A4E4u) + 0x330));
        w2_colour(1);
        w = w2_width(pp_ld_u32(pp_ld_u32(0x8017A4E4u) + 0x330));
        w2_text(x - w, y, pp_ld_u32(pp_ld_u32(0x8017A4E4u) + 0x330));
        r = 0x80115BE8u + (u32)((s32)pp_ld_s16(0x80151AD0u) * 32) + (u32)(i * 8);
        x = (s16)(pp_ld_s32(r - 0x20) + 4);
        y = pp_ld_s16(r - 0x1A);
        pp_st_u8(_fp + 0, (u8)(gear == -1 ? 'R' : gear == 0 ? 'N' : gear + 0x30));
        pp_st_u8(_fp + 1, 0);
        w2_colour(0);
        w2_text(x + 1, y + 1, _fp);
        w2_colour(14);
        w2_text(x, y, _fp);
        np = pp_ld_s16(0x80151AD0u);
    }
    pp_call_v(0x800B65B4u, "f", "render_helper", 1, pp_af(-1.0f));
    return 1;
}

PPRet pp_thunk_func_800EF288(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_func_800EF288((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_800EF288 = { "func_800EF288", 0x800EF288u, "i", 'i', 32, pp_thunk_func_800EF288, 'o' };

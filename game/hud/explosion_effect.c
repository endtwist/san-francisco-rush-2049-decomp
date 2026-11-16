/* gamecore/wave2/ui/overrides/explosion_effect.c — HAND decompilation (wave-2 ui).
 *   ROM addr : 0x800EF8F4   size: 1460 bytes
 *   started from: nothing usable (src/game/game.c's explosion_effect is an invented
 *                 arcade-style body; the work/ attempt is an empty stub)
 *   what it is: (despite the historical name) the per-player 3-digit speed readout:
 *     for each player whose car is not in state 1 (0x80152818[i].0xEF), speed =
 *     |(s16 0x80152818[p].0xF8 >> 2) * K| (K = 0x801245AC, x 0x801245B0 when the
 *     units flag 0x801613AA is set), digits of speed/100, speed/10, speed mod 10 drawn
 *     one by one with an '8' "ghost" under each (dispatch_handler(0)/(14) +
 *     state_utility(x, y, "c")), then the units label string (0x8017A4E4 -> +0x32C
 *     or +0x328) at a y shifted by the inlined object_bytes_sum_global() font metrics.
 *   Written instruction by instruction from tools/port2/ui/mipsdis.py explosion_effect;
 *   the slot_state_setup calls take their IPA parameter in s2 (wave-1 ROM-callee map),
 *   sound_update_channel its IPA parameter in t0 (test/ipa_maps_ui.txt).
 * validated by the oracle (gamecore/wave2/ui/test.sh). */
#include "pp_rt.h"

s32 pp_explosion_effect(u32 arg0);

#define MQ 0x801461D0u                     /* osRecvMesg/osJamMesg queue */
static void locked_slot(s32 sel)
{
    pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(MQ), pp_ai(0), pp_ai(1));
    pp_call_i(0x800B4200u, "i", "slot_state_setup", 1, pp_ai((u32)sel));
    pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai(MQ), pp_ai(0), pp_ai(0));
}

s32 pp_explosion_effect(u32 arg0)
{
    PP_FRAME(fp, 0x120);
    const u32 buf = fp + 0x114;            /* 2-byte string: char, NUL */
    const u32 digits = fp + 0x118;         /* 3 ASCII digits */
    s32 step, i;
    u32 rec;
    (void)arg0;                            /* ROM only spills it to its home slot */

    if (pp_ld_s8(0x8015F72Cu) == 0)
        return 1;
    pp_call_v(0x800B65B4u, "f", "render_helper", 1, pp_af(0.0f));
    pp_st_s32(0x80118E24u, 3);
    pp_st_s32(0x80118E20u, 1);
    locked_slot(pp_ld_s16(0x80151AD0u) == 1 ? 4 : 1);
    step = (s32)pp_call_i(0x800BDDFCu, "i", "camera_shake_update", 1, pp_ai(0x38)) + 1;

    rec = 0x8014A250u;                      /* sp+0x50: per-player 0x808-byte records */
    for (i = 0; i < pp_ld_s16(0x80151AD0u); i++, rec += 0x808) {
        s32 np = pp_ld_s16(0x80151AD0u);
        f32 f0, f6;
        s32 x, y, ylab, d;
        s16 y16;
        u32 s0;

        if (pp_ld_s8(0x80152818u + (u32)pp_ld_s16(rec + 0x7C6) * 0x3B8u + 0xEF) == 1)
            continue;
        f0 = (f32)(pp_ld_s16(0x80152818u + (u32)i * 0x3B8u + 0xF8) >> 2) * pp_ld_f32(0x801245ACu);
        if (pp_ld_s8(0x801613AAu) != 0)
            f0 = f0 * pp_ld_f32(0x801245B0u);
        if (f0 < 0.0f)
            f0 = -f0;
        f6 = f0 / 100.0f;
        {
            u32 v = 0x80115A68u + (u32)np * 32u + (u32)i * 8u;
            y = pp_ld_s32(v - 0x1C);
            x = pp_ld_s32(v - 0x20) - step;
        }
        pp_st_u8(digits + 0, (u8)(pp_rem_s32(pp_f2i_s32(f6), 10) + 0x30));
        pp_st_u8(digits + 1, (u8)(pp_rem_s32(pp_f2i_s32(f0 / 10.0f), 10) + 0x30));
        pp_st_u8(digits + 2, (u8)(pp_rem_s32(pp_f2i_s32(f0), 10) + 0x30));
        locked_slot(np == 1 ? 4 : 1);

        y16 = (s16)y;                      /* lh 0x10a(sp): low half of the y word */
        for (s0 = digits; s0 != digits + 3; s0++, x += step) {
            u8 c;
            pp_st_u8(buf + 1, 0);
            c = pp_ld_u8(s0);
            if (c != 0x3A && c != 0x2E) {  /* not ':' / '.': draw the '8' ghost first */
                pp_st_u8(buf, 0x38);
                pp_call_v(0x800B74A0u, "i", "dispatch_handler", 1, pp_ai(0));
                pp_call_v(0x800B71D4u, "iii", "state_utility", 3, pp_ai((u32)(s32)(s16)x), pp_ai((u32)(s32)y16), pp_ai(buf));
                c = pp_ld_u8(s0);
            }
            pp_st_u8(buf, c);
            pp_call_v(0x800B74A0u, "i", "dispatch_handler", 1, pp_ai(14));
            pp_call_v(0x800B71D4u, "iii", "state_utility", 3, pp_ai((u32)(s32)(s16)x), pp_ai((u32)(s32)y16), pp_ai(buf));
        }

        x = pp_ld_s32(0x80115A48u + (u32)pp_ld_s16(0x80151AD0u) * 32u + (u32)i * 8u);
        {   /* inlined object_bytes_sum_global() font metrics (two sound_update_channel(t0=0)) */
            u8 t1;
            pp_call_v(0x800B3D18u, "i", "sound_update_channel", 1, pp_ai(0));
            t1 = pp_ld_u8(pp_ld_u32(0x801497F0u) + 2);
            pp_call_v(0x800B3D18u, "i", "sound_update_channel", 1, pp_ai(0));
            d = (s16)(pp_ld_u8(pp_ld_u32(0x801497F0u) + 3) + t1);
        }
        ylab = y + d - 4;
        locked_slot(12);
        {
            u32 lab = pp_ld_u32(pp_ld_u32(0x8017A4E4u) + (pp_ld_s8(0x801613AAu) != 0 ? 0x32C : 0x328));
            pp_call_v(0x800B74A0u, "i", "dispatch_handler", 1, pp_ai(0));
            pp_call_v(0x800B71D4u, "iii", "state_utility", 3, pp_ai((u32)(s32)(s16)(x + 1)),
                      pp_ai((u32)(s32)(s16)(ylab + 1)), pp_ai(lab));
            lab = pp_ld_u32(pp_ld_u32(0x8017A4E4u) + (pp_ld_s8(0x801613AAu) != 0 ? 0x32C : 0x328));
            pp_call_v(0x800B74A0u, "i", "dispatch_handler", 1, pp_ai(1));
            pp_call_v(0x800B71D4u, "iii", "state_utility", 3, pp_ai((u32)(s32)(s16)x), pp_ai((u32)(s32)(s16)ylab), pp_ai(lab));
        }
    }
    pp_st_s32(0x80118E24u, 3);
    pp_st_s32(0x80118E20u, 0);
    pp_call_v(0x800B65B4u, "f", "render_helper", 1, pp_af(-1.0f));
    return 1;
}

PPRet pp_thunk_explosion_effect(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_explosion_effect((u32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_explosion_effect = { "explosion_effect", 0x800EF8F4u, "i", 'i', 32, pp_thunk_explosion_effect, 'o' };

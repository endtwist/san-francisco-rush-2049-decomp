/*
 * AnimateSpeed — draws each player's three-digit speed readout.
 *
 * For each player whose car is not finished: speed = |(s16 at 0x80152818[p]+0xF8 >> 2) * K| with K = 0x801245AC (times 0x801245B0 when the
 * units flag 0x801613AA is set). It draws the hundreds, tens and units digits one by one, each over a dim '8', then the units label string
 * (string table +0x32C or +0x328) below.
 *
 * ROM: 0x800EF8F4 (1460 bytes)
 */
#include "pp_rt.h"

s32 pp_AnimateSpeed(u32 arg0);

#define MQ 0x801461D0u                     /* osRecvMesg/osJamMesg queue */
static void locked_slot(s32 sel)
{
    pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(MQ), pp_ai(0), pp_ai(1));
    pp_call_i(0x800B4200u, "i", "text_font_set", 1, pp_ai((u32)sel));
    pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(MQ), pp_ai(0), pp_ai(0));
}

s32 pp_AnimateSpeed(u32 arg0)
{
    PP_FRAME(fp, 0x120);
    const u32 buf = fp + 0x114;            /* 2-byte string: char, NUL */
    const u32 digits = fp + 0x118;         /* 3 ASCII digits */
    s32 step, i;
    u32 rec;
    (void)arg0;                            /* ROM only spills it to its home slot */

    if (pp_ld_s8(0x8015F72Cu) == 0)
        return 1;
    pp_call_v(0x800B65B4u, "f", "text_depth_set", 1, pp_af(0.0f));
    pp_st_s32(0x80118E24u, 3);
    pp_st_s32(0x80118E20u, 1);
    locked_slot(pp_ld_s16(0x80151AD0u) == 1 ? 4 : 1);
    step = (s32)pp_call_i(0x800BDDFCu, "i", "font_char_width", 1, pp_ai(0x38)) + 1;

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
                pp_call_v(0x800B74A0u, "i", "text_color_set", 1, pp_ai(0));
                pp_call_v(0x800B71D4u, "iii", "text_draw", 3, pp_ai((u32)(s32)(s16)x), pp_ai((u32)(s32)y16), pp_ai(buf));
                c = pp_ld_u8(s0);
            }
            pp_st_u8(buf, c);
            pp_call_v(0x800B74A0u, "i", "text_color_set", 1, pp_ai(14));
            pp_call_v(0x800B71D4u, "iii", "text_draw", 3, pp_ai((u32)(s32)(s16)x), pp_ai((u32)(s32)y16), pp_ai(buf));
        }

        x = pp_ld_s32(0x80115A48u + (u32)pp_ld_s16(0x80151AD0u) * 32u + (u32)i * 8u);
        {   /* inlined object_bytes_sum_global() font metrics (two text_font_tables_refresh(t0=0)) */
            u8 t1;
            pp_call_v(0x800B3D18u, "i", "text_font_tables_refresh", 1, pp_ai(0));
            t1 = pp_ld_u8(pp_ld_u32(0x801497F0u) + 2);
            pp_call_v(0x800B3D18u, "i", "text_font_tables_refresh", 1, pp_ai(0));
            d = (s16)(pp_ld_u8(pp_ld_u32(0x801497F0u) + 3) + t1);
        }
        ylab = y + d - 4;
        locked_slot(12);
        {
            u32 lab = pp_ld_u32(pp_ld_u32(0x8017A4E4u) + (pp_ld_s8(0x801613AAu) != 0 ? 0x32C : 0x328));
            pp_call_v(0x800B74A0u, "i", "text_color_set", 1, pp_ai(0));
            pp_call_v(0x800B71D4u, "iii", "text_draw", 3, pp_ai((u32)(s32)(s16)(x + 1)),
                      pp_ai((u32)(s32)(s16)(ylab + 1)), pp_ai(lab));
            lab = pp_ld_u32(pp_ld_u32(0x8017A4E4u) + (pp_ld_s8(0x801613AAu) != 0 ? 0x32C : 0x328));
            pp_call_v(0x800B74A0u, "i", "text_color_set", 1, pp_ai(1));
            pp_call_v(0x800B71D4u, "iii", "text_draw", 3, pp_ai((u32)(s32)(s16)x), pp_ai((u32)(s32)(s16)ylab), pp_ai(lab));
        }
    }
    pp_st_s32(0x80118E24u, 3);
    pp_st_s32(0x80118E20u, 0);
    pp_call_v(0x800B65B4u, "f", "text_depth_set", 1, pp_af(-1.0f));
    return 1;
}

PPRet pp_thunk_AnimateSpeed(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_AnimateSpeed(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_AnimateSpeed = { "AnimateSpeed", 0x800EF8F4u, "i", 'i', 32, pp_thunk_AnimateSpeed, 'o' };

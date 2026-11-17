/*
 * AnimateShifter — draws each player's name and gear letter.
 *
 * An address-taken draw callback: for each player (0x8014A250 + 0x808 * i) it draws the name twice (shadow and face, centred by its width) and a
 * one-letter gear tag: R for gear -1, N for 0, otherwise the gear digit. Text is drawn between depth 0.0 and -1.0; returns 1.
 *
 * ROM: 0x800EF288 (808 bytes)
 */
#include "pp_rt.h"
#include "rom_calls.h"

static void w2_lock(s32 arg)
{
    rom_osRecvMesg(0x801461D0u, 0, 1);
    text_font_set(arg);     /* IPA: $s2 */
    rom_osSendMesg(0x801461D0u, 0, 0);
}

static void w2_text(s32 x, s32 y, u32 str)
{
    text_draw((s32)(s16)x, (s32)(s16)y, str);
}

static void w2_colour(s32 c) { text_color_set(c); }

static s32 w2_width(u32 str)
{
    return text_width(str, -1);
}

s32 pp_AnimateShifter(s32 arg0);

s32 pp_AnimateShifter(s32 arg0)
{
    PP_FRAME(_fp, 8);
    (void)arg0;
    text_depth_set(0.0f);
    s32 n = pp_ld_s16(0x80151AD0u);
    w2_lock(n == 1 ? 0xA : n == 2 ? 0xB : 0xC);
    s32 np = pp_ld_s16(0x80151AD0u);
    u32 pl = 0x8014A250u;
    for (s32 i = 0; i < np; i++, pl += 0x808) {
        s32 gear = pp_ld_s8(pl + 0x730);
        if (pp_ld_s8(0x80161394u) == 0) continue;
        if (pp_ld_s8(pl + 0xA) != 0) continue;
        if (pp_ld_s8(0x80152907u + (u32)(pp_ld_s16(pl + 0x7C6) * 952)) == 1) continue;
        u32 r = 0x80115BE8u + (u32)(np * 32) + (u32)(i * 8);
        s32 x = (s16)(pp_ld_s32(r - 0x20) - 4);
        s32 y = pp_ld_s16(r - 0x1A);
        w2_colour(0);
        s32 w = w2_width(pp_ld_u32(pp_ld_u32(0x8017A4E4u) + 0x330));
        w2_text(x + 1 - w, y + 1, pp_ld_u32(pp_ld_u32(0x8017A4E4u) + 0x330));
        w2_colour(1);
        w = w2_width(pp_ld_u32(pp_ld_u32(0x8017A4E4u) + 0x330));
        w2_text(x - w, y, pp_ld_u32(pp_ld_u32(0x8017A4E4u) + 0x330));
        r = 0x80115BE8u + (u32)(pp_ld_s16(0x80151AD0u) * 32) + (u32)(i * 8);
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
    text_depth_set(-1.0f);
    return 1;
}

PPRet pp_thunk_AnimateShifter(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_AnimateShifter((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_AnimateShifter = { "AnimateShifter", 0x800EF288u, "i", 'i', 32, pp_thunk_AnimateShifter, 'o' };

/* OVERRIDE (hand decompilation) — wave2/loop.
 *   function : attract_text_draw   ROM addr 0x8010A53C   size 616 bytes
 *   source   : written by hand from the ROM disassembly (tools/port2/loop/mdis2.py
 *              attract_text_draw); the only candidate did not parse.
 *   what     : blit callback (template table 0x80115A60): hidden unless game flag 8 is
 *              set and 0x80138660 == 0; otherwise draws a title (string table
 *              0x8017A4F0 + lhu(*0x8017A4EC)*4 + sel*4, sel = 0x80154394) and
 *              0x801543B0 lines from 0x80114A0C + sel*44 at a corner chosen by
 *              0x801543A0 (0..2 / other). Returns 1.
 *   IPA      : slot_state_setup (0x800B4200) takes its argument in $s2.
 * Bar: behavioural identity with the ROM (game/tests/oracle_loop/test.sh oracle). */
#include "pp_rt.h"

static void w2_text(s32 x, s32 y, u32 s)
{
    pp_call_v(0x800B71D4u, "iii", "text_draw", 3, pp_ai((u32)(s32)(s16)x), pp_ai((u32)(s32)(s16)y), pp_ai(s));
}

s32 pp_attract_text_draw(u32 blt);

/* attract_text_draw @ 0x8010A53C: hand decompiled (wave2/loop) */
s32 pp_attract_text_draw(u32 blt)
{
    PP_FRAME(_fp, 0x40);
    (void)_fp;
    s32 hv = (pp_ld_u32(0x801174B4u) & 8) == 0;
    if (!hv) hv = pp_ld_u32(0x80138660u) == 0;
    s32 hide = pp_ld_s8(blt + 0x1A);
    if (hv != hide) {
        pp_st_u8(blt + 0x1A, (u8)hv);
        pp_call_v(0x80094EC8u, "i", "UpdateBlit", 1, pp_ai(blt));
        hide = pp_ld_s8(blt + 0x1A);
    }
    if (hide != 0) return 1;
    s32 x, y;
    switch (pp_ld_u32(0x801543A0u)) {
    case 0: x = 30; y = 30; break;
    case 1: x = 0x122 - pp_ld_s32(0x801543A8u); y = 30; break;
    case 2: x = 30; y = 0x9B - pp_ld_s32(0x801543B0u) * 10; break;
    default: x = 0x122 - pp_ld_s32(0x801543A8u); y = 0x9B - pp_ld_s32(0x801543B0u) * 10; break;
    }
    pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(0x801461D0u), pp_ai(0), pp_ai(1));
    pp_call_i(0x800B4200u, "i", "text_font_set", 1, pp_ai(0xB));     /* IPA: $s2 */
    pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(0x801461D0u), pp_ai(0), pp_ai(0));
    pp_call_v(0x800B74A0u, "i", "text_color_set", 1, pp_ai(0xE));
    x = (s16)x;
    u32 t = pp_ld_u32(0x8017A4F0u) + (u32)pp_ld_u16(pp_ld_u32(0x8017A4ECu)) * 4 + (u32)(pp_ld_s32(0x80154394u) * 4);
    w2_text(x, y, pp_ld_u32(t));
    pp_call_v(0x800B74A0u, "i", "text_color_set", 1, pp_ai(1));
    y += 15;
    for (s32 i = 0; i < pp_ld_s32(0x801543B0u); i++, y += 10)
        w2_text(x, y, pp_ld_u32(0x80114A0Cu + (u32)(pp_ld_s32(0x80154394u) * 44) + (u32)i * 4));
    return 1;
}

PPRet pp_thunk_attract_text_draw(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    r.i = (u32)pp_attract_text_draw(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_attract_text_draw = { "attract_text_draw", 0x8010A53Cu, "i", 'i', 32, pp_thunk_attract_text_draw, 'o' };

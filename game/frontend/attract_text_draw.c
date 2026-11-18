/*
 * attract_text_draw — blit callback that draws the demo overlay text.
 *
 * Hidden unless game state bit 8 is set and 0x80138660 is 0 (updating the blit with UpdateBlit). Otherwise draws a title (string table 0x8017A4F0 + the table index * 4 + selection 0x80154394 * 4) and 0x801543B0 lines from
 * 0x80114A0C + selection * 44 at a corner chosen by 0x801543A0. Returns 1.
 *
 * ROM: 0x8010A53C (616 bytes)
 */
#include "pp_rt.h"
#include "state.h"
#include "rom_calls.h"

static void w2_text(s32 x, s32 y, u32 s)
{
    text_draw((s32)(s16)x, (s32)(s16)y, s);
}

s32 pp_attract_text_draw(u32 blt);

/* attract_text_draw @ 0x8010A53C: hand decompiled (wave2/loop) */
s32 pp_attract_text_draw(u32 blt)
{
    PP_FRAME(_fp, 0x40);
    (void)_fp;
    s32 hv = (LD(g_gstate) & 8) == 0;
    if (!hv) hv = pp_ld_u32(0x80138660u) == 0;
    s32 hide = pp_ld_s8(blt + 0x1A);
    if (hv != hide) {
        pp_st_u8(blt + 0x1A, (u8)hv);
        UpdateBlit(blt);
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
    rom_osRecvMesg(0x801461D0u, 0, 1);
    text_font_set(0xB);     /* IPA: $s2 */
    rom_osSendMesg(0x801461D0u, 0, 0);
    text_color_set(0xE);
    x = (s16)x;
    u32 t = LD(menu_assets.strings) + (u32)pp_ld_u16(LD(menu_assets.header)) * 4 + (u32)(pp_ld_s32(0x80154394u) * 4);
    w2_text(x, y, pp_ld_u32(t));
    text_color_set(1);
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

/*
 * pause_confirm_draw — blit callback of the pause confirm panel.
 *
 * Visible only while the pause kind 0x801170FC is 7 or more (updating the blit's hide byte and UpdateBlit when that changes). Draws the heading
 * (string table +0x360) centred at (0x80117280, 0x80117282 + two lines), and below it two choices, one a quarter width left of centre and one a
 * quarter right, the selected one (0x80117354) in colour 1 and the other in colour 0x16.
 *
 * ROM: 0x8010B9C8 (700 bytes)
 * Native: the blit is a `Blit *` (the original's record type rec9_24 is its layout: hide at +0x1A); the heading is the language string at +0x360 of lang_text.strs and the
 * two choices are the entries at the offset the header halfword +0x30 names in lang_text.strings (native/nat_str.h); the selection is unk_80117284.unk_D0; the lock is arr_801461C0[4].
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_str.h"
#include "rom_calls.h"
#include "frontend/text_native.h"
#include "hud/blit_native.h"

s32 pp_pause_confirm_draw(Blit *blt);

/* draws the string centred on x */
static void draw_centred(s32 x, s32 y, const u8 *str)
{
    u32 w = (u32)pp_text_width(str, -1);

    pp_text_draw((s16)((s16)x - (s32)(w >> 1)), (s16)y, str);
}

s32 pp_pause_confirm_draw(Blit *blt)
{
    const u8 *heading;
    const u8 *choices;
    s32 hv = walk_disable < 7;
    s32 hide = blt->hide;
    s32 x;
    s32 y;
    s32 w;

    if (hv != hide) {
        blt->hide = (s8)(u8)hv;
        pp_UpdateBlit(blt);
        hide = blt->hide;
    }
    if (hide != 0) return 1;
    heading = nat_str_entry(lang_text.strs, 0x360);
    pp_text_depth_set(0.0f);
    pp_text_font_set_locked(0xD);
    x = pause_panel.anchor_x;
    y = pp_text_line_height() * 2 + pause_panel.anchor_y;
    pp_text_font_set_locked(0xA);
    pp_text_color_set(1);
    draw_centred(x, y, heading);
    y += pp_text_line_height();
    w = (s32)pp_text_width(heading, -1);
    choices = (const u8 *)lang_text.strings + (u32)nat_be16(lang_text.header, 0x30) * 4;
    x = pause_panel.anchor_x - w / 4;
    pp_text_color_set(unk_80117284.unk_D0 ? 0x16 : 1);
    draw_centred(x, y, nat_str_entry(choices, 0));
    x = pause_panel.anchor_x + w / 4;
    pp_text_color_set(unk_80117284.unk_D0 ? 1 : 0x16);
    draw_centred(x, y, nat_str_entry(choices, 4));
    pp_text_depth_set(-1.0f);
    return 1;
}

PPRet pp_thunk_pause_confirm_draw(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    r.i = (u32)pp_pause_confirm_draw((Blit *)nat_ptr(a[0].v.i));
    return r;
}
const PPPortInfo pp_info_pause_confirm_draw = { "pause_confirm_draw", 0x8010B9C8u, "i", 'i', 32, pp_thunk_pause_confirm_draw, 'o' };

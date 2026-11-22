/*
 * pause_menu_draw — blit callback of the pause menu.
 *
 * Clears the blit's hide byte (UpdateBlit when it was set); when the blit is visible it draws the eight menu lines in font 10, one under the other from two lines below the
 * pause panel anchor, each centred on the anchor x, the selected one (0x80149D98) in colour 22 and the others in colour 1, under text depth 0.
 *
 * ROM: 0x8010B7FC (460 bytes)
 * Native: the blit is a `Blit *` (hide at +0x1A); the lines are the entries from index +1 of the table the header halfword +0x70 names in lang_text.strings
 * (native/nat_str.h); the selection is menurow; the lock is arr_801461C0[4].
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_str.h"
#include "rom_calls.h"
s16 pp_text_line_height(void);
void pp_UpdateBlit(Blit *spr);
s32 pp_text_font_set(s32 selection);
void pp_text_depth_set(f32 value);
void pp_text_color_set(s32 mode);

s32 pp_pause_menu_draw(Blit *blt);

static void font_lock_set(u32 lock, s32 v)
{
    rom_osRecvMesg(lock, 0, 1);
    pp_text_font_set(v);
    rom_osSendMesg(lock, 0, 0);
}

s32 pp_pause_menu_draw(Blit *blt)
{
    u32 lock = nat_map_n64(&arr_801461C0[4]);
    s8 hide = blt->hide;
    s16 x;
    s32 y;
    s32 i;

    if (hide != 0) {
        blt->hide = 0;
        pp_UpdateBlit(blt);
        hide = blt->hide;
    }
    if (hide == 0) {
        pp_text_depth_set(0.0f);
        font_lock_set(lock, 13);
        x = pause_panel.anchor_x;
        y = pp_text_line_height() * 2 + pause_panel.anchor_y;
        font_lock_set(lock, 10);
        for (i = 0; i != 8; i++) {
            u32 str;

            pp_text_color_set((s32)i == (s32)menurow ? 22 : 1);
            str = nat_map_n64(nat_str_entry(lang_text.strings, (u32)nat_be16(lang_text.header, 112) * 4u + (u32)i * 4u + 4u));
            text_draw((s16)((u32)x - ((u32)text_width(str, -1) >> 1)), (s16)y, str);
            y = y + pp_text_line_height();
        }
        pp_text_depth_set(-1.0f);
    }
    return 1;
}

PPRet pp_thunk_pause_menu_draw(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    r.i = (u32)pp_pause_menu_draw((Blit *)nat_ptr(a[0].v.i));
    return r;
}
const PPPortInfo pp_info_pause_menu_draw = { "pause_menu_draw", 0x8010B7FCu, "i", 'i', 32, pp_thunk_pause_menu_draw, 'g' };

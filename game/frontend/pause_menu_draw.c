/*
 * pause_menu_draw — blit callback of the pause menu.
 *
 * Clears the blit's hide flag (UpdateBlit when it was set). When the blit is visible it draws the eight menu lines in font 10, one under the other
 * from two lines below the pause panel anchor, each centred on the anchor x, the selected one (menurow) in colour 22 and the others in colour 1, under
 * text depth 0. The lines are the eight strings that follow the pause menu title in the string table of lang_text.
 *
 * ROM: 0x8010B7FC (460 bytes)
 */
#include "native/types.h"
#include "native/lang_table.h"
#include "native/nat_locks.h"
#include "frontend/text_native.h"
void pp_UpdateBlit(Blit *spr);

s32 pp_pause_menu_draw(Blit *blt)
{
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
        nat_font_set_locked(13);
        x = pause_panel.anchor_x;
        y = pp_text_line_height() * 2 + pause_panel.anchor_y;
        nat_font_set_locked(10);
        for (i = 0; i != 8; i++) {
            const u8 *str;

            pp_text_color_set((s32)i == (s32)menurow ? 22 : 1);
            str = lang_table_string(lang_text.strings, (u32)nat_be16(lang_text.header, 112) * 4u + (u32)i * 4u + 4u);
            pp_text_draw((s16)((u32)x - ((u32)pp_text_width(str, -1) >> 1)), (s16)y, str);
            y = y + pp_text_line_height();
        }
        pp_text_depth_set(-1.0f);
    }
    return 1;
}

/*
 * title_text_draw — draws a centred title line.
 *
 * Sets depth 0 and draws the title text centred (text_draw_wrapped); title_notice_layout_flag chooses the layout. When it is 1 the title (title_text,
 * font 13, colour 22) is at the top and language string 33 at y 190; otherwise string 32 is drawn at y 185 (font 11, colour 22) and the text colour is
 * set to 1 afterwards.
 *
 * ROM: 0x80100B8C (408 bytes)
 */
#include "native/types.h"
#include "native/lang_table.h"
#include "frontend/text_native.h"
void pp_text_draw_wrapped(s16 x, s16 y, s16 width, s16 height, s16 page, s16 skip_lines, u8 *str);

s32 pp_title_text_draw(Blit *blit)
{
    (void)blit;
    pp_text_depth_set(0.0f);
    justify = 1;
    justify_v = 1;
    if (title_notice_layout_flag == 1) {
        pp_text_font_set_locked(13);
        pp_text_color_set(22);
        pp_text_draw_wrapped(160, 10, 320, 110, -1, 0, title_text);
        pp_text_draw_wrapped(160, 190, 320, 110, -1, 0, lang_table_string(lang_text.strs, 33 * 4));
    } else {
        pp_text_font_set_locked(11);
        pp_text_color_set(22);
        pp_text_draw_wrapped(160, 185, 320, 110, -1, 0, lang_table_string(lang_text.strs, 32 * 4));
        pp_text_color_set(1);
    }
    justify_v = 3;
    justify = 0;
    pp_text_depth_set(-1.0f);
    return 1;
}

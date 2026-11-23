/*
 * audio_options_boxes_create_once — builds a text box once.
 *
 * Returns 1. On the first call (audio_options.boxes_created) outside the front-end states it sets font 13, records whether the current pad is
 * disconnected (audio_options.controller_flag), runs audio_options_title_box_set, and creates a box with ui_box_create sized from the text line
 * height and the rectangle audio_options.layout_x.
 *
 * ROM: 0x800FECA4 (352 bytes)
 */
#include "native/types.h"
#include "native/nat_bounds.h"
#include "frontend/text_native.h"

void pp_audio_options_title_box_set(void);   /* frontend/audio_options_title_box_set.c */
s32 pp_audio_options_boxes_create_once(s32 arg0);

s32 pp_audio_options_boxes_create_once(s32 arg0)
{
    s16 h;

    if (!audio_options.boxes_created) {
        if (!(gstate & 2080636926u)) {
            pp_text_font_set_locked(13);
            audio_options.controller_flag = (s8)!NAT_AT(pads, menu_player).connected;
            pp_audio_options_title_box_set();
            h = (s16)((s16)pp_text_line_height() * 2 + 10);
            pp_text_font_set_locked(10);
            pp_ui_box_create(audio_options.layout_x - 8, h - 4, audio_options.layout_width + audio_options.layout_x + 8,
                              h + audio_options.layout_height + 4, 176, 0, 0, 0);
        }
        audio_options.boxes_created = 1;
    }
    return 1;
}

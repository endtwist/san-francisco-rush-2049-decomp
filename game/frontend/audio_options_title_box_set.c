/*
 * audio_options_title_box_set — places the title box of the race-setup page.
 *
 * Same layout code as options_title_box_place, for audio_options.title_box: selects font 13, measures the title (with the player number when the controller flag is
 * clear, otherwise a string from the text table), moves the box with ui_box_move or creates it with ui_box_create, centred at x 152.
 *
 * ROM: 0x800D67C0 (332 bytes)
 * Native: the buffer is a local array; the strings are `const u8 *` of the language table (native/lang_table.h).
 */
#include "native/nat_host.h"
#include "native/lang_table.h"
#include "render/rdl_text.h"

UiBox * pp_ui_box_create(s32 x1, s32 y1, s32 x2, s32 y2, s32 style, s32 anim, s32 anim_id, s32 own);
s32 pp_text_width(const u8 *str, s16 maxlen);

s32 pp_text_font_set(s32 selection);
s16 pp_text_line_height(void);

void pp_ui_box_move_record(const UiBox *box, s32 x1, s32 y1, s32 x2, s32 y2);   /* frontend/ui_box_move.c */

s32 pp_text_sprintf(u8 *dst, const u8 *fmt, const RdlArg *args);

void pp_audio_options_title_box_set(void)
{
    u8 buf[80];
    s32 w;

    memset(buf, 0, sizeof buf);
    nat_text_lock_take();
    pp_text_font_set(13);
    nat_text_lock_give();
    if (audio_options.controller_flag) {
        const RdlArg args[] = { { 'i', { .i = (s32)(menu_player + 1) } }, { 'p', { .p = lang_table_string(lang_text.strs, 233 * 4u) } }, { 0, { 0 } } };

        pp_text_sprintf(buf, fmt_audio_box, args);
        w = pp_text_width(buf, -1);
    } else {
        w = pp_text_width(lang_table_string(lang_text.strs, 52 * 4u), -1);
    }
    if (audio_options.title_box != NULL) {
        pp_ui_box_move_record(audio_options.title_box, 152 - w / 2, 6, w / 2 + 168, (s16)pp_text_line_height() + 14);
    } else {
        audio_options.title_box = pp_ui_box_create(152 - w / 2, 6, w / 2 + 168, (s16)pp_text_line_height() + 14, 176, 0, 0, 0);
    }
}

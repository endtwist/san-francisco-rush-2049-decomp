/*
 * video_options_title_box_set — creates or moves the top banner box of the video options screen.
 *
 * Under the text lock it selects font 13 (text_font_set). It then measures a string: when video_options.controller_flag is nonzero, the text
 * built by text_sprintf from video_title_format, the number menu_player + 1 and language string 0x3A4; otherwise language string 0xD4. The box
 * is video_options.title_box. It is centred on x = 160, at y = 6, as wide as the text plus 16 and as tall as the font line height plus 8: moved
 * with ui_box_move_record if the box exists, created with ui_box_create otherwise. No text is drawn here.
 *
 * ROM: 0x800B574C (332 bytes)
 */
#include "native/types.h"
#include "native/nat_host.h"
#include "native/nat_str.h"
#include "render/rdl_text.h"
UiBox * pp_ui_box_create(s32 x1, s32 y1, s32 x2, s32 y2, s32 style, s32 word40, s32 word44, s32 own);
void pp_ui_box_move_record(const UiBox *box, s32 x1, s32 y1, s32 x2, s32 y2);   /* frontend/ui_box_move.c */

#define TITLE_CENTER_X 160   /* the banner box: centred here, TITLE_TOP from the top, padded around the text */
#define TITLE_PAD_X 8
#define TITLE_TOP 6
#define TITLE_PAD_Y 8
#define TITLE_BOX_STYLE 176

void pp_video_options_title_box_set(void);
s32 pp_text_font_set(s32 selection);                                    /* frontend/text_font_set.c */
s32 pp_text_width(const u8 *str, s16 maxlen);                           /* frontend/text_width.c */
s16 pp_text_line_height(void);                                          /* frontend/text_line_height.c */
s32 pp_text_sprintf(u8 *dst, const u8 *fmt, const RdlArg *args);        /* render/rdl_text_sprintf.c */

void pp_video_options_title_box_set(void)
{
    u8 buf[0x4C];
    s32 half_w, w;
    u32 line;

    memset(buf, 0, sizeof buf);
    nat_text_lock_take();
    pp_text_font_set(13);
    nat_text_lock_give();
    if (video_options.controller_flag != 0) {
        RdlArg args[3];

        args[0].k = 'i';
        args[0].v.i = (s32)((u32)menu_player + 1u);
        args[1].k = 'p';
        args[1].v.p = nat_str_entry(lang_text.strs, 0x3A4);
        args[2].k = 0;
        args[2].v.i = 0;
        pp_text_sprintf(buf, video_title_format, args);
        w = pp_text_width(buf, -1);
    } else {
        w = pp_text_width(nat_str_entry(lang_text.strs, 0xD4), -1);
    }
    line = (u32)(s32)pp_text_line_height();
    half_w = w / 2;
    if (video_options.title_box != NULL) {
        pp_ui_box_move_record(video_options.title_box, TITLE_CENTER_X - TITLE_PAD_X - half_w, TITLE_TOP, TITLE_CENTER_X + TITLE_PAD_X + half_w,
                              (s32)(line + TITLE_TOP + TITLE_PAD_Y));
    } else {
        video_options.title_box = pp_ui_box_create(TITLE_CENTER_X - TITLE_PAD_X - half_w, TITLE_TOP, TITLE_CENTER_X + TITLE_PAD_X + half_w,
                                                   (s32)(line + TITLE_TOP + TITLE_PAD_Y), TITLE_BOX_STYLE, 0, 0, 0);
    }
}

/*
 * video_options_title_box_set — creates or moves the top banner box (the name does not
 * match).
 *
 * Despite the name nothing loops. Under the text lock it selects font 13
 * (text_font_set). It then measures a string: when video_options.controller_flag is
 * nonzero, the text built by text_sprintf from video_title_format, the
 * number unk_8015698C + 1 and the language string 0x3A4; otherwise the language string 0xD4. The box is
 * video_options.title_box. The box is centred on x = 160, at y = 6, as wide as the text
 * plus 16 and as tall as the font line height plus 8: moved with ui_box_move_record if
 * the box exists, created with ui_box_create otherwise. No text is drawn
 * here.
 *
 * ROM: 0x800B574C (332 bytes)
 * Native: the 76-byte buffer is a local array the text sprintf writes directly; the strings are `const u8 *` of the language table
 * (native/nat_str.h); the text routines (font, sprintf, width, line height) and the box routines are called directly with typed arguments;
 * video_options.title_box is the box record (a typed pointer member).
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_host.h"
#include "native/nat_str.h"
#include "render/rdl_text.h"
arr_80116DE4_t * pp_ui_box_create(s32 x1, s32 y1, s32 x2, s32 y2, s32 style, s32 word40, s32 word44, s32 own);
void pp_ui_box_move_record(const arr_80116DE4_t *box, s32 x1, s32 y1, s32 x2, s32 y2);   /* frontend/ui_box_move.c */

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
        args[0].v.i = (s32)((u32)unk_8015698C + 1u);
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
        pp_ui_box_move_record(video_options.title_box, (s32)(0x98 - half_w), 6, (s32)(half_w + 0xA8), (s32)(line + 0xE));
    } else {
        video_options.title_box = pp_ui_box_create((u32)(0x98 - half_w), 6, (u32)(half_w + 0xA8), line + 0xE, 0xB0, 0, 0, 0);
    }
}

/*
 * video_options_title_box_set — creates or moves the top banner box (the name does not
 * match).
 *
 * Despite the name nothing loops. Under the lock 0x801461D0 it selects font 13
 * (text_font_set). It then measures a string: when the byte 0x8011AD6C is
 * nonzero, the text built by text_sprintf from the format at 0x80122614, the
 * number *0x8015698C + 1 and a field (+0x3A4) of the record pointed to by
 * 0x8017A4E4; otherwise the string at +0xD4 of that record. The box handle lives
 * at 0x8011AD68. The box is centred on x = 160, at y = 6, as wide as the text
 * plus 16 and as tall as the font line height plus 8: moved with ui_box_move if
 * the handle is set, created with ui_box_create otherwise. No text is drawn
 * here.
 *
 * ROM: 0x800B574C (332 bytes)
 * Native: the 76-byte buffer is a local array (registered for the text sprintf callee with nat_local_addr); the strings are `const u8 *` of the language table
 * (native/nat_str.h); the text routines (font, sprintf, width, line height) are called directly; the format is video_title_format. The box handle is
 * video_options.title_box; ui_box_move / ui_box_create take the group by its handle until the box records are one type.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_buf.h"
#include "native/nat_str.h"
#include "render/rdl_text.h"
#include "rom_calls.h"
arr_80116DE4_t * pp_ui_box_create(s32 x1, s32 y1, s32 x2, s32 y2, s32 style, s32 word40, s32 word44, s32 own);
#undef text_font_set   /* rom_calls.h: the registry calls; the text routines below are called directly */
#undef text_width
#undef text_line_height

void pp_video_options_title_box_set(void);
s32 pp_text_font_set(s32 selection);                                    /* frontend/text_font_set.c */
s32 pp_text_width(const u8 *str, s16 maxlen);                           /* frontend/text_width.c */
s16 pp_text_line_height(void);                                          /* frontend/text_line_height.c */
s32 pp_text_sprintf(u8 *dst, const u8 *fmt, const RdlArg *args);        /* render/rdl_text_sprintf.c */

void pp_video_options_title_box_set(void)
{
    u8 buf[0x4C];
    u32 q = nat_map_n64(&arr_801461C0[4]);
    s32 half_w, w;
    u32 line;

    memset(buf, 0, sizeof buf);
    nat_local_addr(buf, sizeof buf);
    rom_osRecvMesg(q, 0, 1);
    pp_text_font_set(13);
    rom_osSendMesg(q, 0, 0);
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
    if (video_options.title_box != 0) {
        ui_box_move((u32)video_options.title_box, (u32)(0x98 - half_w), 6, (u32)(half_w + 0xA8), line + 0xE);
    } else {
        video_options.title_box = (s32)nat_map_n64(pp_ui_box_create((u32)(0x98 - half_w), 6, (u32)(half_w + 0xA8), line + 0xE, 0xB0, 0, 0, 0));
    }
    nat_local_release(buf);
}

PPRet pp_thunk_video_options_title_box_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_video_options_title_box_set();
    return r;
}
const PPPortInfo pp_info_video_options_title_box_set = { "video_options_title_box_set", 0x800B574Cu, "", 'v', 32, pp_thunk_video_options_title_box_set, 'o' };

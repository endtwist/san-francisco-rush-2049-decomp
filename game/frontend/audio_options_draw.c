/*
 * audio_options_draw — draws the four-row race-setup options page.
 *
 * Task handler (the argument is the task record, passed on to audio_options_slide_draw once the rows are built; returns 1). The title is "CONTROLLER %d %s" in the
 * pad-config mode (the pad-config bits of gstate with the controller flag of audio_options), otherwise the page title string, centred at y 10. Then four rows (the
 * selected row in colour 0x16): the label right-aligned left of the value column and the upper-cased value to its right: sfx volume, music volume, the song (or its
 * special names) and the music mode. Ends with screen_fade_set(-1) and resets the text shadow colours to the menu defaults.
 *
 * ROM: 0x800FF298 (1164 bytes)
 * Native: the strings are entries of the language tables (lang_text.strs, and lang_text.strings indexed through the halfwords of lang_text.header), read with nat_be32 /
 * nat_be16 (native/lang_table.h); the value text is a local array.
 */
#include "native/nat_host.h"
#include "native/nat_bounds.h"
#include "native/lang_table.h"
#include "render/rdl_text.h"

void screen_fade_set(f32 amount);

s32 pp_text_font_set(s32 selection);
void pp_text_color_set(s32 mode);
void pp_text_depth_set(f32 value);
s16 pp_text_line_height(void);
void screen_fade_set(f32 amount);

void pp_text_draw(s16 x, s16 y, const u8 *object);
s32 pp_text_width(const u8 *str, s16 maxlen);
u8 *pp_text_strcpy(u8 *destination, const u8 *source);

void pp_audio_options_slide_draw(void);
s32 pp_text_sprintf(u8 *dst, const u8 *fmt, const RdlArg *args);

#define BUF_LEN 0x34

static void font_lock_set(s32 v)
{
    nat_text_lock_take();
    pp_text_font_set(v);
    nat_text_lock_give();
}
static u32 width(const u8 *s) { return (u32)pp_text_width(s, -1); }
static const u8 *str(u32 off) { return lang_table_string(lang_text.strs, off); }
static const u8 *tbl(u32 idxoff, u32 k)
{
    return lang_table_string(lang_text.strings, (u32)nat_be16(lang_text.header, idxoff) * 4u + k * 4u);
}

s32 pp_audio_options_draw(Blit *blt)
{
    u8 buf[BUF_LEN + 1];
    s32 y, cx, row;

    if (audio_options.rows_built == 1) {
        pp_audio_options_slide_draw();
        return 1;
    }
    memset(buf, 0, sizeof buf);
    pp_text_depth_set(0.0f);
    font_lock_set(13);
    pp_text_color_set(1);
    if ((gstate & 0x7C0000u) && audio_options.controller_flag != 0) {
        const RdlArg args[] = { { 'i', { .i = (s32)(menu_player + 1) } }, { 'p', { .p = lang_table_string(lang_text.strs, 0x3A4) } }, { 0, { 0 } } };

        pp_text_sprintf(buf, fmt_audio_title, args);
        pp_text_draw((s16)(0xA0 - (width(buf) >> 1)), 10, buf);
    } else {
        u32 w = width(str(0xD0));

        pp_text_draw((s16)(0xA0 - (w >> 1)), 10, str(0xD0));
    }
    y = pp_text_line_height() * 2 + 10;
    font_lock_set(10);
    cx = audio_options.layout_value_x;
    for (row = 0; row != 4; row++) {
        s32 xv = (s16)(cx + 5), xl = (s16)(cx - 5);
        const u8 *label = tbl(0x4E, (u32)row);
        u32 w;
        s32 yy;
        u8 *p;

        pp_text_color_set(row == audio_options.selected_row ? 0x16 : 1);
        w = width(label);
        yy = (s16)y;
        pp_text_draw((s16)((u32)xl - w), (s16)yy, label);
        switch (row) {
        case 0:
            {
                const RdlArg args[] = { { 'i', { .i = (s32)options.sfx_volume } }, { 0, { 0 } } };

                pp_text_sprintf(buf, fmt_audio_sfx, args);
            }
            break;
        case 1:
            {
                const RdlArg args[] = { { 'i', { .i = (s32)options.music_volume } }, { 0, { 0 } } };

                pp_text_sprintf(buf, fmt_audio_music, args);
            }
            break;
        case 2: {
            s32 v = audio_options.song;
            const u8 *s;

            if (v == 12)
                s = str(0x88);
            else if (v == 13)
                s = tbl(0x20, 0);
            else
                s = NAT_AT(song_name_strings, v);
            pp_text_strcpy(buf, s);
            break;
        }
        default:
            pp_text_strcpy(buf, tbl(0x50, (u32)(s32)options.music_mode));
            break;
        }
        for (p = buf; *p != 0; p++) {
            u8 ch = *p;

            *p = ch >= 0x61 && ch < 0x7B ? (u8)(ch ^ 0x20) : ch;
        }
        pp_text_draw((s16)xv, (s16)yy, buf);
        y += pp_text_line_height();
    }
    screen_fade_set(-1.0f);
    text_shadow.shadow_color_a = text_defaults.menu_shadow_a;
    text_shadow.shadow_color_b = text_defaults.menu_shadow_b;
    pp_text_depth_set(-1.0f);
    return 1;
}

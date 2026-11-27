/*
 * audio_options_layout_measure -- measures the audio options screen and stores its box layout.
 *
 * Under the graphics lock it selects font 10 and measures the four option rows: the widest label (w0) from the label string table of the current
 * language, and the widest value text (w1) per row: rows 0-1 the fixed strings of the layout record, row 2 fourteen upper-cased strings (the 12 names
 * plus two looked up elsewhere), row 3 two strings from the same table. Results go to audio_options.layout_*: width = w0 + w1 + 10, height = line height
 * * rows, x = 160 - width / 2, value column x = x + w0 + 5.
 *
 * ROM: 0x800D6E7C
 */
#include "native/types.h"
#include "native/lang_table.h"
#include "native/nat_lock_ids.h"
s32 pp_text_width(const u8 *str, s16 maxlen);
s32 pp_text_font_set(s32 selection);
s16 pp_text_line_height(void);
u8 *pp_text_strcpy(u8 *destination, const u8 *source);

#define AUDIO_OPTION_ROWS 4

void pp_audio_options_layout_measure(void);

void pp_audio_options_layout_measure(void)
{
    u8 buf[48];
    u32 w0;
    u32 w1;
    u32 v;
    s32 row;
    s32 i;
    u8 *p;
    u8 c;

    memset(buf, 0, sizeof buf);
    nat_lock_take(NAT_LOCK_FONT);
    pp_text_font_set(10);
    nat_lock_give(NAT_LOCK_FONT);
    w0 = 0;
    w1 = 0;
    for (row = 0; row < AUDIO_OPTION_ROWS; row++) {
        const u8 *label = lang_table_string(lang_text.strings, (u32)(nat_be16(lang_text.header, 78) * 4) + (u32)(row * 4));

        v = pp_text_width(label, -1);
        if (w0 < v) {
            w0 = pp_text_width(label, -1);
        }
        if (row == 0 || row == 1) {
            v = pp_text_width(&audio_options_strings.value_str_a[0], -1);
            if (w1 < v) {
                w1 = pp_text_width(&audio_options_strings.value_str_b, -1);
            }
        } else if (row == 2) {
            for (i = 0; i != 14; i++) {
                if (i < 12) {
                    pp_text_strcpy(buf, song_name_strings[i]);
                } else if (i == 12) {
                    pp_text_strcpy(buf, lang_table_string(lang_text.strs, 136));
                } else if (i == 13) {
                    pp_text_strcpy(buf, lang_table_string(lang_text.strings, (u32)nat_be16(lang_text.header, 32) * 4u));
                }
                for (p = buf; (c = *p) != 0; p++) {
                    if (c >= 97 && c < 123) {
                        *p = (u8)(c ^ 32);
                    } else {
                        *p = c;
                    }
                }
                v = pp_text_width(buf, -1);
                if (w1 < v) {
                    w1 = pp_text_width(buf, -1);
                }
            }
        } else if (row == 3) {
            const u8 *first = lang_table_string(lang_text.strings, (u32)nat_be16(lang_text.header, 80) * 4u);
            const u8 *second = lang_table_string(lang_text.strings, (u32)(nat_be16(lang_text.header, 80) + 1) * 4u);

            v = pp_text_width(first, -1);
            if (w1 < v) {
                w1 = pp_text_width(first, -1);
            }
            v = pp_text_width(second, -1);
            if (w1 < v) {
                w1 = pp_text_width(second, -1);
            }
        }
    }
    audio_options.layout_width = (s32)(w0 + w1 + 10);
    audio_options.layout_height = (s32)((u32)pp_text_line_height() * AUDIO_OPTION_ROWS);
    audio_options.layout_x = 160 - audio_options.layout_width / 2;
    audio_options.layout_value_x = (s32)((u32)audio_options.layout_x + w0 + 5);
}

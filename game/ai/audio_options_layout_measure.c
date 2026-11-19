/*
 * audio_options_layout_measure — measures the audio options screen and
 * stores its box layout.
 *
 * Under the graphics lock (0x801461D0) it selects font 10 and measures the
 * four option rows: the widest label (w0) from the label string table at
 * 0x8017A4F0, and the widest value text (w1) per row: rows 0-1 the fixed
 * strings at 0x8011F6E8/0x8011F6EC, row 2 fourteen
 * upper-cased strings (the 12 names at 0x80110030 plus two looked up
 * elsewhere), row 3 two strings from the same table. Results go to
 * 0x80110650: [1] width = w0 + w1 + 10, [2] height = line height * rows,
 * [0] x = 160 - width / 2, [3] value column x = x + w0 + 5.
 *
 * ROM: 0x800D6E7C (852 bytes)
 * Native: the 48-byte frame buffer is a local array (nat_frame_local); the strings are `const u8 *` taken from the string tables (native/nat_str.h) and passed to the callees
 * that still take N64 addresses; the layout is audio_options.layout_*. The lock word is arr_801461C0[4].
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_buf.h"
#include "native/nat_str.h"
#include "rom_calls.h"

void pp_audio_options_layout_measure(void);

void pp_audio_options_layout_measure(void)
{
    u8 buf[48];
    u32 buf_addr;
    u32 lock = nat_map_n64(&arr_801461C0[4]);
    u32 w0;
    u32 w1;
    u32 v;
    s32 row;
    s32 off;
    s32 count;
    s32 i;
    u8 *p;
    u8 c;

    memset(buf, 0, sizeof buf);
    buf_addr = nat_frame_local(buf, sizeof buf, 48, 0);
    rom_osRecvMesg(lock, 0, 1);
    text_font_set(10);
    rom_osSendMesg(lock, 0, 0);
    w0 = 0;
    count = 0;
    w1 = 0;
    row = 0;
    off = 0;
    do {
        const u8 *label = nat_str_entry(lang_text.strings, (u32)(nat_be16(lang_text.header, 78) * 4) + (u32)off);

        v = text_width(nat_map_n64(label), -1);
        if (w0 < v) {
            w0 = text_width(nat_map_n64(label), -1);
        }
        if (row == 0 || row == 1) {
            v = text_width(nat_map_n64(&unk_8011F6E4.unk_4[0]), -1);
            if (w1 < v) {
                w1 = text_width(nat_map_n64(&unk_8011F6E4.unk_8), -1);
            }
        } else if (row == 2) {
            for (i = 0; i != 14; i++) {
                if (i < 12) {
                    text_strcpy(buf_addr, arr_80110030[i]);
                } else if (i == 12) {
                    text_strcpy(buf_addr, nat_map_n64(nat_str_entry(lang_text.strs, 136)));
                } else if (i == 13) {
                    text_strcpy(buf_addr, nat_map_n64(nat_str_entry(lang_text.strings, (u32)nat_be16(lang_text.header, 32) * 4u)));
                }
                for (p = buf; (c = *p) != 0; p++) {
                    if (c >= 97 && c < 123) {
                        *p = (u8)(c ^ 32);
                    } else {
                        *p = c;
                    }
                }
                v = text_width(buf_addr, -1);
                if (w1 < v) {
                    w1 = text_width(buf_addr, -1);
                }
            }
        } else if (row == 3) {
            u32 first = nat_map_n64(nat_str_entry(lang_text.strings, (u32)nat_be16(lang_text.header, 80) * 4u));
            u32 second = nat_map_n64(nat_str_entry(lang_text.strings, (u32)(nat_be16(lang_text.header, 80) + 1) * 4u));

            v = text_width(first, -1);
            if (w1 < v) {
                w1 = text_width(first, -1);
            }
            v = text_width(second, -1);
            if (w1 < v) {
                w1 = text_width(second, -1);
            }
        }
        count++;
        off = off + 4;
        row++;
    } while (row != 4);
    audio_options.layout_width = (s32)(w0 + w1 + 10);
    audio_options.layout_height = (s32)((u32)text_line_height() * (u32)count);
    audio_options.layout_x = 160 - audio_options.layout_width / 2;
    audio_options.layout_value_x = (s32)((u32)audio_options.layout_x + w0 + 5);
    nat_local_release(buf);
}

PPRet pp_thunk_audio_options_layout_measure(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_audio_options_layout_measure();
    return r;
}
const PPPortInfo pp_info_audio_options_layout_measure = { "audio_options_layout_measure", 0x800D6E7Cu, "", 'v', 32, pp_thunk_audio_options_layout_measure, 'g' };

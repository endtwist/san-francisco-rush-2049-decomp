/*
 * audio_options_slide_draw — draws the race-settings summary panel.
 *
 * A title string (text table ROM: 0x8017A4E4 +0xD0, centred), then four rows (audio_options_rows + 0x40 * i; a row is skipped while its slide-in value at +8 lies between two limits), each a label (string table 0x8017A4F0) and a value
 * printed with sprintf or text_strcpy into a stack buffer and upper-cased. Text positions come from title_pos_calc (fifth argument is the output x, y).
 *
 * ROM: 0x800FEE04 (1172 bytes)
 * Native: the rows are audio_options_row_data[] (the angle at +8 and the anchor vector at +0x30; the value anchors are the rows four on), the title anchor is audio_options.rows_11_pos_pos, the strings are the
 * language tables (nat_be32 of the entries, handed on as addresses to the callees that still take them), the 52-byte value buffer is a local array (nat_frame_local) and the screen position of
 * title_pos_calc is a local s16 pair (NAT_CALL). The limits at slide_dim_hi ... slide_select_angle are slide_dim_hi ... .
 *
 * dc-const: 80124828=4032B8C2,8012482C=3EB2B8C2,80124830=401C61AA,80124834=3F32B8C2,80124838=3FC90FDB   (the limits and the colour threshold compiled in)
 * dc-vary: 801102BC=4032B8C2; 801102BC=3EB2B8C2; 801102BC=401C61AA; 801102BC=3F32B8C2; 801102BC=3FC90FDB; 801102FC=4032B8C2; 801102FC=3EB2B8C2; 801102FC=401C61AA; 801102FC=3F32B8C2; 801102FC=3FC90FDB; 8011033C=4032B8C2; 8011033C=3EB2B8C2; 8011033C=401C61AA; 8011033C=3F32B8C2; 8011033C=3FC90FDB; 8011037C=4032B8C2; 8011037C=3EB2B8C2; 8011037C=401C61AA; 8011037C=3F32B8C2; 8011037C=3FC90FDB
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_host.h"
#include "native/nat_buf.h"
#include "native/nat_bounds.h"
#include "native/nat_str.h"
#include "native/nat_stage.h"
#include "render/rdl_text.h"

s32 pp_text_font_set(s32 selection);
void pp_text_color_set(s32 mode);
void pp_text_depth_set(f32 value);
void screen_fade_set(f32 amount);

void pp_audio_options_slide_draw(void);
void pp_text_draw(s16 x, s16 y, const u8 *object);
s32 pp_text_width(const u8 *str, s16 maxlen);
u8 *pp_text_strcpy(u8 *destination, const u8 *source);
s32 pp_text_sprintf(u8 *dst, const u8 *fmt, const RdlArg *args);
void title_pos_calc(s32 idx, const f32 *node, const f32 *gfx, f32 *cam, s16 *xy);

_Static_assert(offsetof(View, eye) == offsetof(View, orientation) + 9 * sizeof(f32), "View.rot_0 and View.pos_24 are twelve consecutive floats");

static void w2_lock_setup(s32 v)
{
    nat_text_lock_take();
    pp_text_font_set(v);
    nat_text_lock_give();
}
static void w2_pos(const f32 *node, s16 xy[2])
{
    title_pos_calc(0, node, views[0].orientation, NULL, xy);
}
static void w2_text(s32 x, s32 y, const u8 *s)
{
    pp_text_draw((s16)x, (s16)y, s);
}
static void w2_copy_tint(void)
{
    u32 a = text_defaults.menu_shadow_a, b = text_defaults.menu_shadow_b;
    text_shadow.shadow_color_a = a;
    text_shadow.shadow_color_b = b;
}

/* audio_options_slide_draw @ 0x800FEE04: hand decompiled (wave2/loop) */
void pp_audio_options_slide_draw(void)
{
    u8 buf[0x35];                 /* the 52 bytes of the original's frame, and a terminator after them for the upper-casing loop */
    s16 out[2];
    s32 i;
    s32 x, y;
    u32 w;
    f32 l28, l26, l24, l22;

    memset(buf, 0, sizeof buf);
    pp_text_depth_set(0.0f);
    justify_v = 1;
    justify = 0;
    w2_lock_setup(0xD);
    pp_text_color_set(1);
    w2_pos(audio_options.rows_11_pos_pos, out);
    x = out[0];
    y = out[1];
    w = (u32)pp_text_width(nat_str_entry(lang_text.strs, 0xD0), -1);
    w2_text(x - (s32)(w >> 1), y, nat_str_entry(lang_text.strs, 0xD0));
    w2_lock_setup(0xB);
    l28 = slide_dim_hi;
    l26 = slide_dim_lo;
    l24 = slide_hidden_hi;
    l22 = slide_hidden_lo;
    for (i = 0; i < 4; i++) {
        const AudioOptionsRowData *row = &audio_options_row_data[i];
        f32 v = row->ang;
        const u8 *lab;

        if (l22 < v && v < l24)
            continue;
        if (l26 < v && v < l28)
            screen_fade_set(128.0f);
        else
            screen_fade_set(-1.0f);
        if (row->ang < slide_select_angle) {
            w2_copy_tint();
            pp_text_color_set(1);
        } else {
            w2_copy_tint();
            pp_text_color_set(0x16);
        }
        w2_pos(row->anchor_pos, out);
        x = out[0] - 0x37;
        y = out[1];
        lab = nat_str_entry(lang_text.strings, (u32)nat_be16(lang_text.header, 0x4E) * 4u + (u32)i * 4u);
        w2_text(x, y, lab);
        switch (i) {
        case 0:
            {
                const RdlArg args[] = { { 'i', { .i = (s32)options.sfx_volume } }, { 0, { 0 } } };

                pp_text_sprintf(buf, fmt_slide_sfx, args);
            }
            break;
        case 1:
            {   /* the ROM's second "%d" is the same string as the first */
                const RdlArg args[] = { { 'i', { .i = (s32)options.music_volume } }, { 0, { 0 } } };

                pp_text_sprintf(buf, fmt_slide_sfx, args);
            }
            break;
        case 2: {
            s32 m = audio_options.song;
            const u8 *str;
            if (m == 12)
                str = nat_str_entry(lang_text.strs, 0x88);
            else if (m == 13)
                str = nat_str_entry(lang_text.strings, (u32)nat_be16(lang_text.header, 0x20) * 4u);
            else
                str = NAT_AT(song_name_strings, m);
            pp_text_strcpy(buf, str);
            break;
        }
        default: {
            const u8 *str = nat_str_entry(lang_text.strings, (u32)(options.music_mode * 4) + (u32)nat_be16(lang_text.header, 0x50) * 4u);
            pp_text_strcpy(buf, str);
            break;
        }
        }
        for (u8 *p = buf; *p != 0; p++) {
            u8 c = *p;
            *p = c >= 0x61 && c < 0x7B ? (u8)(c ^ 0x20) : c;
        }
        w2_pos(audio_options_row_data[i + 4].anchor_pos, out);
        x = out[0] - 0x23;
        y = out[1];
        w2_text(x, y, buf);
    }
    justify_v = 3;
    justify = 0;
    screen_fade_set(-1.0f);
    w2_copy_tint();
    pp_text_depth_set(-1.0f);
}

PPRet pp_thunk_audio_options_slide_draw(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_audio_options_slide_draw();
    return r;
}
const PPPortInfo pp_info_audio_options_slide_draw = { "audio_options_slide_draw", 0x800FEE04u, "", 'v', 32, pp_thunk_audio_options_slide_draw, 'o' };

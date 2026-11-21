/*
 * audio_options_slide_draw — draws the race-settings summary panel.
 *
 * A title string (text table 0x8017A4E4 +0xD0, centred), then four rows (0x801102B4 + 0x40 * i; a row is skipped while its slide-in value at +8 lies between two limits), each a label (string table 0x8017A4F0) and a value
 * printed with sprintf or text_strcpy into a stack buffer and upper-cased. Text positions come from title_pos_calc (fifth argument is the output x, y).
 *
 * ROM: 0x800FEE04 (1172 bytes)
 * Native: the rows are arr_801102B4[] (the angle at +8 and the anchor vector at +0x30; the value anchors are the rows four on), the title anchor is audio_options.rows_11_pos_pos, the strings are the
 * language tables (nat_be32 of the entries, handed on as addresses to the callees that still take them), the 52-byte value buffer is a local array (nat_frame_local) and the screen position of
 * title_pos_calc is a local s16 pair (NAT_CALL). The limits at 0x80124828 ... 0x80124838 are unk_80124828 ... .
 *
 * dc-const: 80124828=4032B8C2,8012482C=3EB2B8C2,80124830=401C61AA,80124834=3F32B8C2,80124838=3FC90FDB   (the limits and the colour threshold compiled in)
 * dc-vary: 801102BC=4032B8C2; 801102BC=3EB2B8C2; 801102BC=401C61AA; 801102BC=3F32B8C2; 801102BC=3FC90FDB; 801102FC=4032B8C2; 801102FC=3EB2B8C2; 801102FC=401C61AA; 801102FC=3F32B8C2; 801102FC=3FC90FDB; 8011033C=4032B8C2; 8011033C=3EB2B8C2; 8011033C=401C61AA; 8011033C=3F32B8C2; 8011033C=3FC90FDB; 8011037C=4032B8C2; 8011037C=3EB2B8C2; 8011037C=401C61AA; 8011037C=3F32B8C2; 8011037C=3FC90FDB
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_buf.h"
#include "native/nat_bounds.h"
#include "native/nat_str.h"
#include "native/nat_stage.h"
#include "render/rdl_text.h"
#include "rom_calls.h"

s32 pp_text_font_set(s32 selection);
void pp_text_color_set(s32 mode);
void pp_text_depth_set(f32 value);
void (screen_fade_set)(f32 amount);

void pp_audio_options_slide_draw(void);
s32 pp_text_sprintf(u8 *dst, const u8 *fmt, const RdlArg *args);
void (title_pos_calc)(s32 idx, const f32 *node, const f32 *gfx, f32 *cam, s16 *xy);

_Static_assert(offsetof(View, pos_24) == offsetof(View, rot_0) + 9 * sizeof(f32), "View.rot_0 and View.pos_24 are twelve consecutive floats");

/* the original's frame (0xF0 bytes): the two halfwords title_pos_calc writes (x at +0xB8, y at +0xBA) and the value text at +0xBC */
#define XY_SLOT NAT_FRAME_ADDR(0xF0, 0xB8)

static void w2_lock_setup(s32 v)
{
    rom_osRecvMesg(0x801461D0u, 0, 1);
    pp_text_font_set(v);
    rom_osSendMesg(0x801461D0u, 0, 0);
}
static void w2_pos(const f32 *node, s16 xy[2])
{
    NAT_CALL(title_pos_calc(0, nat_map_n64(node), nat_map_n64(&views[0]), 0, XY_SLOT),
             (title_pos_calc)(0, node, views[0].rot_0, NULL, xy),
             nat_local_s16v(XY_SLOT, xy, 2));
}
static void w2_text(s32 x, s32 y, u32 s)
{
    text_draw((s32)(s16)x, (s32)(s16)y, s);
}
static void w2_copy_tint(void)
{
    u32 a = text_801146BC.menu_shadow_a, b = text_801146BC.menu_shadow_b;
    text_80118E28.shadow_color_a = a;
    text_80118E28.shadow_color_b = b;
}

/* audio_options_slide_draw @ 0x800FEE04: hand decompiled (wave2/loop) */
void pp_audio_options_slide_draw(void)
{
    u8 buf[0x35];                 /* the 52 bytes of the original's frame, and a terminator after them for the upper-casing loop */
    u32 buf_addr;
    s16 out[2];
    s32 i;
    s32 x, y;
    u32 w;
    f32 l28, l26, l24, l22;

    memset(buf, 0, sizeof buf);
    buf_addr = nat_frame_local(buf, 0x34, 0xF0, 0xBC);
    NAT_LOAD_BYTES(buf_addr, buf, 0x34);
    pp_text_depth_set(0.0f);
    justify_v = 1;
    justify = 0;
    w2_lock_setup(0xD);
    pp_text_color_set(1);
    w2_pos(audio_options.rows_11_pos_pos, out);
    x = out[0];
    y = out[1];
    w = (u32)text_width(nat_be32(lang_text.strs, 0xD0), -1);
    w2_text(x - (s32)(w >> 1), y, nat_be32(lang_text.strs, 0xD0));
    w2_lock_setup(0xB);
    l28 = unk_80124828;
    l26 = unk_8012482C;
    l24 = unk_80124830;
    l22 = unk_80124834;
    for (i = 0; i < 4; i++) {
        const arr_801102B4_t *row = &arr_801102B4[i];
        f32 v = row->ang;
        u32 lab;

        if (l22 < v && v < l24)
            continue;
        if (l26 < v && v < l28)
            (screen_fade_set)(128.0f);
        else
            (screen_fade_set)(-1.0f);
        if (row->ang < unk_80124838) {
            w2_copy_tint();
            pp_text_color_set(1);
        } else {
            w2_copy_tint();
            pp_text_color_set(0x16);
        }
        w2_pos(row->pos_30, out);
        x = out[0] - 0x37;
        y = out[1];
        lab = nat_be32(lang_text.strings, (u32)nat_be16(lang_text.header, 0x4E) * 4u + (u32)i * 4u);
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
            u32 str;
            if (m == 12)
                str = nat_be32(lang_text.strs, 0x88);
            else if (m == 13)
                str = nat_be32(lang_text.strings, (u32)nat_be16(lang_text.header, 0x20) * 4u);
            else
                str = NAT_AT(arr_80110030, m);
            text_strcpy(buf_addr, str);
            break;
        }
        default: {
            u32 str = nat_be32(lang_text.strings, (u32)(options.music_mode * 4) + (u32)nat_be16(lang_text.header, 0x50) * 4u);
            text_strcpy(buf_addr, str);
            break;
        }
        }
        for (u8 *p = buf; *p != 0; p++) {
            u8 c = *p;
            *p = c >= 0x61 && c < 0x7B ? (u8)(c ^ 0x20) : c;
        }
        NAT_STAGE_BYTES(buf_addr, buf, 0x34);
        w2_pos(arr_801102B4[i + 4].pos_30, out);
        x = out[0] - 0x23;
        y = out[1];
        w2_text(x, y, buf_addr);
    }
    justify_v = 3;
    justify = 0;
    (screen_fade_set)(-1.0f);
    w2_copy_tint();
    pp_text_depth_set(-1.0f);
    nat_local_release(buf);
}

PPRet pp_thunk_audio_options_slide_draw(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_audio_options_slide_draw();
    return r;
}
const PPPortInfo pp_info_audio_options_slide_draw = { "audio_options_slide_draw", 0x800FEE04u, "", 'v', 32, pp_thunk_audio_options_slide_draw, 'o' };

/*
 * audio_options_draw — draws the four-row race-setup options page.
 *
 * Task handler (the argument is the task record, passed on to audio_options_slide_draw in state 1; returns 1). The title is "CONTROLLER %d %s" in the pad-config mode (bit 0x7C0000 of 0x801174B4 and
 * 0x8011064C), otherwise string +0xD0, centred at y 10. Then four rows (selected row 0x80110638 in colour 0x16): the label right-aligned at x 0x8011065C - 5 and the value at +5, upper-cased: laps and opponents
 * ("%d" of 0x80146115 and 0x80146114), the setting named by 0x80110640 and the choice at 0x80146117. Ends with screen_fade_set(-1) and copies 0x801146BC / 0x801146C0 to 0x80118E28 / 0x80118E2C.
 *
 * ROM: 0x800FF298 (1164 bytes)
 * Native: the task record is the blit (`Blit *`, handed on to audio_options_slide_draw by address); the strings are entries of the language tables (lang_text.strs, and lang_text.strings with the
 * halfword index of lang_text.header: menu_assets.header / .strings are those two words, 0x8017A4EC / 0x8017A4F0), read with nat_be32 / nat_be16 (native/nat_str.h) and handed on as addresses to the
 * callees that still take them; the value text is a 52-byte local array at its frame address (nat_frame_local); the four values are options.sfx_volume, options.music_volume, audio_options.song and
 * options.music_mode.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_buf.h"
#include "native/nat_bounds.h"
#include "native/nat_stage.h"
#include "native/nat_str.h"
#include "render/rdl_text.h"
#include "rom_calls.h"

s32 pp_text_font_set(s32 selection);
void pp_text_color_set(s32 mode);
void pp_text_depth_set(f32 value);
s16 pp_text_line_height(void);
void (screen_fade_set)(f32 amount);

s32 pp_audio_options_draw(Blit *blt);
void pp_audio_options_slide_draw(void);
s32 pp_text_sprintf(u8 *dst, const u8 *fmt, const RdlArg *args);

/* the original's frame is 0x120 bytes; the text buffer is its slot at +0xEC (52 bytes, up to the saved column at +0x118) */
#define FRAME_SIZE 0x120u
#define BUF_OFF 0xECu
#define BUF_LEN 0x34

static void font_lock_set(u32 lock, s32 v)
{
    rom_osRecvMesg(lock, 0, 1);
    pp_text_font_set(v);
    rom_osSendMesg(lock, 0, 0);
}
static u32 width(u32 s) { return (u32)text_width(s, -1); }
static u32 str(u32 off) { return nat_map_n64(nat_str_entry(lang_text.strs, off)); }
static u32 tbl(u32 idxoff, u32 k)
{
    return nat_map_n64(nat_str_entry(lang_text.strings, (u32)nat_be16(lang_text.header, idxoff) * 4u + k * 4u));
}

s32 pp_audio_options_draw(Blit *blt)
{
    u8 buf[BUF_LEN + 1];
    u32 buf_addr;
    u32 lock = nat_map_n64(&arr_801461C0[4]);
    s32 y, cx, row;

    if (audio_options.rows_built == 1) {
        pp_audio_options_slide_draw();
        return 1;
    }
    memset(buf, 0, sizeof buf);
    buf_addr = nat_frame_local(buf, BUF_LEN, FRAME_SIZE, BUF_OFF);
    NAT_LOAD_BYTES(buf_addr, buf, BUF_LEN);
    pp_text_depth_set(0.0f);
    font_lock_set(lock, 13);
    pp_text_color_set(1);
    if ((gstate & 0x7C0000u) && audio_options.controller_flag != 0) {
        const RdlArg args[] = { { 'i', { .i = (s32)(unk_8015698C + 1) } }, { 'p', { .p = nat_str_entry(lang_text.strs, 0x3A4) } }, { 0, { 0 } } };

        pp_text_sprintf(buf, fmt_audio_title, args);
        NAT_STAGE_BYTES(buf_addr, buf, BUF_LEN);
        text_draw((u32)(s32)(s16)(0xA0 - (width(buf_addr) >> 1)), 10, buf_addr);
    } else {
        u32 w = width(str(0xD0));

        text_draw((u32)(s32)(s16)(0xA0 - (w >> 1)), 10, str(0xD0));
    }
    y = pp_text_line_height() * 2 + 10;
    font_lock_set(lock, 10);
    cx = audio_options.layout_value_x;
    for (row = 0; row != 4; row++) {
        s32 xv = (s16)(cx + 5), xl = (s16)(cx - 5);
        u32 label = tbl(0x4E, (u32)row);
        u32 w;
        s32 yy;
        u8 *p;

        pp_text_color_set(row == audio_options.selected_row ? 0x16 : 1);
        w = width(label);
        yy = (s16)y;
        text_draw((u32)(s32)(s16)((u32)xl - w), (u32)yy, label);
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
            u32 s;

            if (v == 12)
                s = str(0x88);
            else if (v == 13)
                s = tbl(0x20, 0);
            else
                s = NAT_AT(arr_80110030, v);
            text_strcpy(buf_addr, s);
            break;
        }
        default:
            text_strcpy(buf_addr, tbl(0x50, (u32)(s32)options.music_mode));
            break;
        }
        for (p = buf; *p != 0; p++) {
            u8 ch = *p;

            *p = ch >= 0x61 && ch < 0x7B ? (u8)(ch ^ 0x20) : ch;
        }
        NAT_STAGE_BYTES(buf_addr, buf, BUF_LEN);
        text_draw((u32)(s32)(s16)xv, (u32)yy, buf_addr);
        y += pp_text_line_height();
    }
    (screen_fade_set)(-1.0f);
    text_80118E28.shadow_color_a = text_801146BC.menu_shadow_a;
    text_80118E28.shadow_color_b = text_801146BC.menu_shadow_b;
    pp_text_depth_set(-1.0f);
    nat_local_release(buf);
    return 1;
}

PPRet pp_thunk_audio_options_draw(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    r.i = (u32)pp_audio_options_draw((Blit *)nat_map_host(a[0].v.i));
    return r;
}
const PPPortInfo pp_info_audio_options_draw = { "audio_options_draw", 0x800FF298u, "i", 'i', 32, pp_thunk_audio_options_draw, 'o' };

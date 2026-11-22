/*
 * results_player_panel_anim — blit callback that draws each player's panel on the results screen.
 *
 * For each of the 0x80151AD0 players: when the player's state byte (0x80154618[i]) is 1 it runs game_results_exit for that player; otherwise, unless the player's record (0x8014A118 + 0x4C * i) has port 5, it draws the
 * place and name line in the player's panel (layout table 0x80113EE0 + n * 96 + i * 24) and then either the "press start" prompt box or the results menu: rows from the scroll position (0x8014A100[i]) to 11 (row 8
 * skipped, at most 0x8014A10A rows), the selected row (0x8014A0F8[i]) in colour 0x16, and row 10 with its value. The blit argument is never used. Returns 1.
 *
 * ROM: 0x80100564 (1576 bytes)
 * Native: the panel of player i is results_layout[(players - 1) * 4 + i] (the y and x words, the width the prompt box halves; the halfwords the box code reads are the low halves of the x, y, width and
 * height words); the strings are entries of the menu strings (lang_text.strings with the header halfwords 0x20 / 0x22 / 0x26, nat_be16 / nat_be32) and of lang_text.strs; the two text buffers (the clipped name,
 * 16 bytes, and the line, 84 bytes) are local arrays at their frame addresses (nat_frame_local); game_results_exit is called directly at the switch (NAT_CALL).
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
void pp_text_draw_wrapped(s16 x, s16 y, s16 width, s16 height, s16 page, s16 skip_lines, u8 *str);

void pp_text_color_set(s32 mode);
s32 pp_text_font_set(s32 selection);
void pp_text_depth_set(f32 value);
s16 pp_text_line_height(void);

s32 pp_results_player_panel_anim(Blit *blt);
s32 pp_text_sprintf(u8 *dst, const u8 *fmt, const RdlArg *args);
void pp_text_ellipsize_to_width(u8 *dst, const u8 *src, s16 maxWidth);
void pp_game_results_exit(s32 arg);

/* the original's frame is 0x168 bytes: the clipped name at +0x104 (16 bytes), the line at +0x114 (84 bytes) */
#define FRAME_SIZE 0x168u
#define TMP_OFF 0x104u
#define TMP_LEN 0x10
#define TXT_OFF 0x114u
#define TXT_LEN 0x54

static void w2_text(s32 x, s32 y, u32 s)
{
    text_draw((s32)(s16)x, (s32)(s16)y, s);
}
static void w2_colour(s32 c) { pp_text_color_set(c); }
static u32 w2_width(u32 s) { return (u32)text_width(s, -1); }
static const ResultsLayout *w2_layout(s32 i)
{
    return &NAT_AT(results_layout, (nplayers - 1) * 4 + i);
}
/* the entry of the menu strings table named by the header halfword at idx_off, entry k */
static u32 w2_str(u32 idx_off, s32 k)
{
    return nat_map_n64(nat_str_entry(lang_text.strings, (u32)nat_be16(lang_text.header, idx_off) * 4u + (u32)(k * 4)));
}

/* results_player_panel_anim @ 0x80100564: hand decompiled (wave2/loop) */
s32 pp_results_player_panel_anim(Blit *blt)
{
    u8 txt[TXT_LEN + 1], tmp[TMP_LEN + 1];
    u32 txt_addr, tmp_addr;
    u32 lock = nat_map_n64(&arr_801461C0[4]);
    s32 i;

    (void)blt;
    memset(txt, 0, sizeof txt);
    memset(tmp, 0, sizeof tmp);
    txt_addr = nat_frame_local(txt, TXT_LEN, FRAME_SIZE, TXT_OFF);
    tmp_addr = nat_frame_local(tmp, TMP_LEN, FRAME_SIZE, TMP_OFF);
    NAT_LOAD_BYTES(txt_addr, txt, TXT_LEN);
    NAT_LOAD_BYTES(tmp_addr, tmp, TMP_LEN);
    pp_text_depth_set(0.0f);
    for (i = 0; i < nplayers; i++) {
        const PlayerRec *rec;
        const ResultsLayout *lay;
        s8 joined;
        s32 x, y, rx, ry, drawn, j;
        u32 w;

        if (NAT_AT(arr_80154618, i) == 1) {
            NAT_CALL(game_results_exit(i), pp_game_results_exit(i));
            continue;
        }
        rec = &NAT_AT(players, i);
        rom_osRecvMesg(lock, 0, 1);
        pp_text_font_set(0xB);
        rom_osSendMesg(lock, 0, 0);
        if (rec->port == 5)
            continue;
        joined = NAT_AT(unk_8015418C, i);
        if (joined != 1 && !(gstate & 0x7C0000u))
            continue;
        lay = w2_layout(i);
        y = lay->y;
        x = lay->x;
        w2_colour((s32)NAT_AT(arr_801146AC, i));
        y += 10;
        if (NAT_AT(pads, i).connected == 0) {
            const RdlArg args[] = { { 'i', { .i = i + 1 } }, { 'p', { .p = nat_str_entry(lang_text.strs, 0x3A4) } }, { 0, { 0 } } };

            pp_text_sprintf(txt, fmt_results_pad, args);
        } else {
            const RdlArg args[] = { { 'p', { .p = tmp } }, { 0, { 0 } } };

            pp_text_ellipsize_to_width(tmp, rec->handle_48->object->name, 0x45);
            pp_text_sprintf(txt, nat_str_entry(lang_text.strs, 0x94), args);
        }
        w = w2_width(txt_addr);
        w2_text(x - (s32)(w >> 1), y, txt_addr);
        pp_text_line_height();
        if (joined == 0) {
            s32 bw;

            if (!(gstate & 0x7C0000u))
                continue;
            w2_colour(1);
            justify_v = 1;
            justify = 1;
            lay = w2_layout(i);
            bw = lay->width;
            pp_text_draw_wrapped((s32)(s16)lay->x, (s32)(s16)lay->box_y, (s32)(s16)(bw / 2), (s32)(s16)lay->height, -1, 0, nat_str_entry(lang_text.strs, 0x98));
            justify_v = 3;
            justify = 0;
            continue;
        }
        lay = w2_layout(i);
        rx = lay->x + 10;
        ry = lay->y + 0x18;
        drawn = 0;
        for (j = 0; j != 12; j++) {
            u32 s;
            s32 ty;

            if (j < NAT_AT(results_scroll, i).position)
                continue;
            if (j == 8)
                continue;
            if (NAT_AT(paks, rec->port).rumble_pak == 0 && j == 10)
                w2_colour(3);
            else
                w2_colour(j == NAT_AT(arr_8014A0F8, i) ? 0x16 : 1);
            s = w2_str(0x26, j);
            if (j == 11) {
                s32 cx = (s16)w2_layout(i)->x;

                w = w2_width(s);
                ty = (s16)ry;
                w2_text(cx - (s32)(w >> 1), ty, s);
            } else {
                s32 lx = (s16)rx;

                w = w2_width(s);
                ty = (s16)ry;
                w2_text(lx - (s32)w, ty, s);
            }
            if (j == 10) {
                if (NAT_AT(paks, rec->port).rumble_pak == 0)
                    s = w2_str(0x20, 0);
                else
                    s = w2_str(0x22, (s8)rec->handle_48->object->ctrl[10]);
                w2_text((s16)(rx + 0x14), ty, s);
            }
            drawn++;
            ry += 16;
            if (!(drawn < ncols))
                break;
        }
    }
    pp_text_depth_set(-1.0f);
    nat_local_release(txt);
    nat_local_release(tmp);
    return 1;
}

PPRet pp_thunk_results_player_panel_anim(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    r.i = (u32)pp_results_player_panel_anim((Blit *)nat_map_host(a[0].v.i));
    return r;
}
const PPPortInfo pp_info_results_player_panel_anim = { "results_player_panel_anim", 0x80100564u, "i", 'i', 32, pp_thunk_results_player_panel_anim, 'o' };

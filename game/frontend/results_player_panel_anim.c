/*
 * results_player_panel_anim — blit callback that draws each player's panel on the results screen.
 *
 * For each of the nplayers players: when the player's board is built (player_board_built[i] == 1) it runs game_results_exit for that player;
 * otherwise, unless the player's record has port 5, it draws the name line (the controller-removed notice, or the profile name) in the player's panel
 * (results_layout) and then either the "press start" prompt box or the results menu: rows from the scroll position (results_scroll) to 11 (row 8
 * skipped, at most ncols rows), the selected row (player_board_cursor) in colour 0x16, and row 10 with its value. The blit argument is not used.
 * Returns 1.
 *
 * ROM: 0x80100564 (1576 bytes)
 */
#include "native/types.h"
#include "native/host.h"
#include "native/array_bounds.h"
#include "native/lang_table.h"
#include "native/n64_stage.h"
#include "render/rdl_text.h"
#include "frontend/text_native.h"
void pp_text_draw_wrapped(s16 x, s16 y, s16 width, s16 height, s16 page, s16 skip_lines, u8 *str);

s32 pp_text_sprintf(u8 *dst, const u8 *fmt, const RdlArg *args);
void pp_text_ellipsize_to_width(u8 *dst, const u8 *src, s16 maxWidth);
void pp_game_results_exit(s32 arg);

#define TMP_LEN 0x10     /* the clipped name */
#define TXT_LEN 0x54     /* the line */

static void draw_text(s32 x, s32 y, const u8 *s)
{
    pp_text_draw((s16)x, (s16)y, s);
}
static void set_colour(s32 c) { pp_text_color_set(c); }
static u32 text_width_px(const u8 *s) { return (u32)pp_text_width(s, -1); }
static const ResultsLayout *layout_of(s32 i)
{
    return &ARRAY_AT(results_layout, (nplayers - 1) * 4 + i);
}
/* the entry of the menu strings table named by the header halfword at idx_off, entry k */
static const u8 *menu_string(u32 idx_off, s32 k)
{
    return (lang_table_string(lang_text.strings, (u32)bytes_be16(lang_text.header, idx_off) * 4u + (u32)(k * 4)));
}

s32 pp_results_player_panel_anim(Blit *blt)
{
    u8 txt[TXT_LEN + 1], tmp[TMP_LEN + 1];
    s32 i;

    (void)blt;
    memset(txt, 0, sizeof txt);
    memset(tmp, 0, sizeof tmp);
    pp_text_depth_set(0.0f);
    for (i = 0; i < nplayers; i++) {
        const PlayerRec *rec;
        const ResultsLayout *lay;
        s8 joined;
        s32 x, y, rx, ry, drawn, j;
        u32 w;

        if (ARRAY_AT(player_board_built, i) == 1) {
            pp_game_results_exit(i);
            continue;
        }
        rec = &ARRAY_AT(players, i);
        text_mutex_take();
        pp_text_font_set(0xB);
        text_mutex_give();
        if (rec->port == 5)
            continue;
        joined = ARRAY_AT(player_board_active, i);
        if (joined != 1 && !(gstate & 0x7C0000u))
            continue;
        lay = layout_of(i);
        y = lay->y;
        x = lay->x;
        set_colour((s32)ARRAY_AT(player_text_colors, i));
        y += 10;
        if (ARRAY_AT(pads, i).connected == 0) {
            const RdlArg args[] = { { 'i', { .i = i + 1 } }, { 'p', { .p = lang_table_string(lang_text.strs, 0x3A4) } }, { 0, { 0 } } };

            pp_text_sprintf(txt, fmt_results_pad, args);
        } else {
            const RdlArg args[] = { { 'p', { .p = tmp } }, { 0, { 0 } } };

            pp_text_ellipsize_to_width(tmp, rec->profile->slot->name, 0x45);
            pp_text_sprintf(txt, lang_table_string(lang_text.strs, 0x94), args);
        }
        w = text_width_px(txt);
        draw_text(x - (s32)(w >> 1), y, txt);
        pp_text_line_height();
        if (joined == 0) {
            s32 bw;

            if (!(gstate & 0x7C0000u))
                continue;
            set_colour(1);
            justify_v = 1;
            justify = 1;
            lay = layout_of(i);
            bw = lay->width;
            pp_text_draw_wrapped((s32)(s16)lay->x, (s32)(s16)lay->box_y, (s32)(s16)(bw / 2), (s32)(s16)lay->height, -1, 0, lang_table_string(lang_text.strs, 0x98));
            justify_v = 3;
            justify = 0;
            continue;
        }
        lay = layout_of(i);
        rx = lay->x + 10;
        ry = lay->y + 0x18;
        drawn = 0;
        for (j = 0; j != 12; j++) {
            const u8 *s;
            s32 ty;

            if (j < ARRAY_AT(results_scroll, i).position)
                continue;
            if (j == 8)
                continue;
            if (ARRAY_AT(paks, rec->port).rumble_pak == 0 && j == 10)
                set_colour(3);
            else
                set_colour(j == ARRAY_AT(player_board_cursor, i) ? 0x16 : 1);
            s = menu_string(0x26, j);
            if (j == 11) {
                s32 cx = (s16)layout_of(i)->x;

                w = text_width_px(s);
                ty = (s16)ry;
                draw_text(cx - (s32)(w >> 1), ty, s);
            } else {
                s32 lx = (s16)rx;

                w = text_width_px(s);
                ty = (s16)ry;
                draw_text(lx - (s32)w, ty, s);
            }
            if (j == 10) {
                if (ARRAY_AT(paks, rec->port).rumble_pak == 0)
                    s = menu_string(0x20, 0);
                else
                    s = menu_string(0x22, (s8)rec->profile->slot->ctrl[10]);
                draw_text((s16)(rx + 0x14), ty, s);
            }
            drawn++;
            ry += 16;
            if (!(drawn < ncols))
                break;
        }
    }
    pp_text_depth_set(-1.0f);
    return 1;
}

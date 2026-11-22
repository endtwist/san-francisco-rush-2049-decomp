/*
 * fe10_ptend — end-of-race screens.
 *
 * pause_msg_box_update (0x800B438C) is the message box; highscore_name_entry_draw draws the high-score name entry; results_stunts_table_draw and results_standings_battle_draw draw the stunt and battle
 * results tables. They share the text lock helper (osRecvMesg on the display lock, set the font, osSendMesg) and the results background box.
 *
 * ROM: 0x800B438C (552 bytes)  pause_msg_box_update
 * ROM: 0x80104704  highscore_name_entry_draw
 * ROM: 0x80102448 (1336 bytes)  results_stunts_table_draw
 * ROM: 0x80101904 (1152 bytes)  results_standings_battle_draw
 *
 * Native: the state is the model's own: the players' profile chain (players[i].handle_48->object->name), the stunt score records, the finish order of the cars (slots_80143F54_s1),
 * the results box rectangles, the name entry cursors and letters. The strings of the language tables are typed pointers (nat_str_entry). The text and box callees are called directly; the
 * message box handle stays the id ui_box_create answers. text_sprintf has no native function: it is called through the registry with a frame-local buffer and the format as the ROM
 * string address (FMT_*), and the buffers are the locals the original kept in its frame.
 */
#include "runtime/pp_rt.h"
#include <string.h>
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "native/nat_buf.h"
#include "native/nat_str.h"
#include "native/nat_stage.h"
#include "rom_calls.h"

void pp_text_depth_set(f32 value);
s32 pp_text_font_set(s32 selection);
void pp_text_color_set(s32 mode);
s16 pp_text_line_height(void);
s32 pp_text_width(const u8 *str, s16 maxlen);
void pp_text_draw(s16 x, s16 y, const u8 *object);
void pp_text_ellipsize_to_width(u8 *dst, const u8 *src, s16 maxWidth);
void pp_results_cell_box_draw(s32 x, s32 width, const u8 *color, s32 y, s32 height);

void msg_box_draw(void);
void hs_entry_draw(s32 p);
void stunt_results_draw(void);
void battle_results_draw(void);

/* text_sprintf formats: ROM strings (the callee reads them from the image) */
#define FMT_PAUSE_CONTROLLER 0x801210B0u   /* "%d %s": the controller number and the language string */
#define FMT_PAUSE_PLAYER 0x801210C4u       /* "%s %s": the player's name and the language string */
#define FMT_NUMBER 0x8012035Cu             /* "%d" */
#define FMT_STUNT_KEY 0x80120390u
#define FMT_STUNT_BEST 0x80120394u
#define FMT_STUNT_TRICK 0x80120398u

#define STR_BLANK_NAME 0x80120354u         /* the string a computer car's row shows */

/* the text lock: osRecvMesg on the display message queue, set the font, osSendMesg */
static void font_lock_set(s32 font)
{
    u32 queue = nat_map_n64(&arr_801461C0[4]);

    rom_osRecvMesg(queue, 0, 1);
    pp_text_font_set(font);
    rom_osSendMesg(queue, 0, 0);
}

static s32 text_width_of(const u8 *s) { return pp_text_width(s, -1); }
static const u8 *lang_str(u32 off) { return nat_str_entry(lang_text.strs, off); }
/* entry k of the menu string list that the header's halfword at byte `header_off` starts */
static const u8 *menu_str(u32 header_off, u32 k)
{
    return nat_str_entry(lang_text.strings, (u32)nat_be16(lang_text.header, header_off) * 4u + k * 4u);
}
static void text_at(s32 x, s32 y, const u8 *s) { pp_text_draw((s16)x, (s16)y, s); }

/* {0,0,0,0xC0}; then for a tinted cell team 0 -> byte 2, 1 -> byte 0, 2 -> bytes 1+0, 3 -> byte 1 */
static void box_colour_set(u8 *c)
{
    c[0] = 0;
    c[1] = 0;
    c[2] = 0;
    c[3] = 0xC0;
}
static void box_colour_tint(u8 *c, s32 team)
{
    if (team == 0)
        c[2] = 0x80;
    else if (team == 1)
        c[0] = 0x80;
    else if (team == 2) {
        c[1] = 0x80;
        c[0] = 0x80;
    } else if (team == 3)
        c[1] = 0x80;
}

/* ---- 0x800B438C ------------------------------------------------------------------------------ */
#define MSG_FRAME 0x98u
#define MSG_BUF_OFF 0x48u
#define MSG_BUF_LEN 0x50

void msg_box_draw(void)
{
    u8 buf[MSG_BUF_LEN];
    u32 buf_addr;
    const u8 *str;
    s32 w;
    s32 x;
    s32 y;

    memset(buf, 0, sizeof buf);
    buf_addr = nat_frame_local(buf, MSG_BUF_LEN, MSG_FRAME, MSG_BUF_OFF);
    NAT_LOAD_BYTES(buf_addr, buf, MSG_BUF_LEN);
    font_lock_set(0xD);
    if (unk_80117284.unk_CC != 0) {
        pp_call_v(0x800B4360u, "iiii", "text_sprintf", 4, pp_ai(buf_addr), pp_ai(FMT_PAUSE_CONTROLLER),
                  pp_ai((u32)(unk_8015698C + 1)), pp_ai(nat_map_n64(lang_str(0x3A4))));
        NAT_STAGE_BYTES(buf_addr, buf, MSG_BUF_LEN);
        w = text_width_of(buf);
    } else {
        u32 state = (u32)walk_disable;

        if (state == 7 || state == 8) {
            str = menu_str(0x70, state);
            w = text_width_of(str);
        } else if (state == 6) {
            w = 0;
        } else {
            const u8 *name = NAT_AT(players, unk_8015698C).handle_48->object->name;

            pp_call_v(0x800B4360u, "iiii", "text_sprintf", 4, pp_ai(buf_addr), pp_ai(FMT_PAUSE_PLAYER),
                      pp_ai(nat_map_n64(name)), pp_ai(nat_map_n64(menu_str(0x70, 0))));
            NAT_STAGE_BYTES(buf_addr, buf, MSG_BUF_LEN);
            w = text_width_of(buf);
        }
    }
    x = pause_panel.anchor_x;
    y = pause_panel.anchor_y;
    if (pause_panel.box == 0)
        pause_panel.box = ui_box_create(-0x14, 0, -10, 10, 0xB0, 0, 0, 0);
    if (w == 0) {
        ui_box_move(pause_panel.box, -0x14, 0, -10, 10);
        nat_local_release(buf);
        return;
    }
    {
        s32 h = pp_text_line_height();
        s32 half = w / 2;

        ui_box_move(pause_panel.box, x - half - 8, y - 4, half + x + 8, h + y + 4);
    }
    nat_local_release(buf);
}

/* ---- 0x80104704 ------------------------------------------------------------------------------ */
/* the screen position of player p's name entry: the box record of the entry group, y at +2 and x at +8 */
static const ResultsBox *entry_box(s32 p) { return &NAT_AT(results_player_boxes, 4 * (s32)nplayers + p - 4); }

/* centred text: x - (width >> 1) */
static void centred_text(s32 x, s32 y, const u8 *s)
{
    u32 w = (u32)text_width_of(s);

    text_at((s32)((u32)x - (w >> 1)), y, s);
}

/* one of the three keys: colour 0x16 when the cursor is on it, else 0x10 */
static void key_draw(s32 cursor, s32 key, s32 x, s32 y, const u8 *label)
{
    pp_text_color_set(cursor == key ? 0x16 : 0x10);
    centred_text(x, y, label);
}

void hs_entry_draw(s32 p)
{
    u8 letter[2] = { 0, 0 };
    const s16 *cursor;
    const u8 *charset;
    s32 y;
    s32 x;
    s32 row_y;
    s32 col_x;
    s32 kx;
    s32 i;

    font_lock_set(0xC);
    y = entry_box(p)->y;
    x = entry_box(p)->centre_x;
    pp_text_color_set(1);
    {
        u32 w = (u32)text_width_of(lang_str(0x258));

        text_at((s32)((u32)x - (w >> 1)), y + 4, lang_str(0x258));   /* the ROM re-reads the pointer */
    }
    y = entry_box(p)->y;
    x = entry_box(p)->centre_x;
    pp_text_color_set(0x16);
    centred_text(x, y + 0xF, NAT_AT(entry_names, p).chars);
    y = entry_box(p)->y + 0x1E;
    x = entry_box(p)->centre_x;
    row_y = (s16)y;
    cursor = &NAT_AT(name_entry, p).cell;
    charset = name_entry_80117420.charset;
    col_x = x - 0x30;
    for (i = 0; i != 0x36; i++) {
        letter[0] = charset[i];
        pp_text_color_set(*cursor == i ? 0x16 : 1);
        centred_text(col_x, row_y, letter);
        col_x += 0xC;
        if ((i + 1) % 9 == 0) {
            y += 0xA;
            col_x = entry_box(p)->centre_x;
            row_y = (s16)y;
            col_x -= 0x30;
        }
    }
    kx = entry_box(p)->centre_x - 0x24;
    key_draw(*cursor, -3, kx, row_y, &unk_801149A8[8]);
    kx += 0x24;
    key_draw(*cursor, -2, kx, row_y, &unk_801149A8[0]);
    kx += 0x24;
    key_draw(*cursor, -1, kx, row_y, &unk_801149A8[4]);
}

/* ---- 0x80102448 ------------------------------------------------------------------------------ */
#define STUNT_FRAME 0x178u
#define STUNT_NUM_OFF 0x140u
#define STUNT_NUM_LEN 0x20
#define STUNT_ROWS 0xD

void stunt_results_draw(void)
{
    u8 col[4];
    u8 name_buf[0x20];
    u8 num[STUNT_NUM_LEN];
    u32 num_addr;
    s32 cols = num_humans + 1;
    s32 r;
    s32 c;

    memset(num, 0, sizeof num);
    num_addr = nat_frame_local(num, STUNT_NUM_LEN, STUNT_FRAME, STUNT_NUM_OFF);
    NAT_LOAD_BYTES(num_addr, num, STUNT_NUM_LEN);
    memset(name_buf, 0, sizeof name_buf);
    for (r = 0; r < STUNT_ROWS; r++) {
        if (cols <= 0)
            continue;
        for (c = 0; c != cols; c++) {
            s32 y;
            s32 x;
            s32 xo;
            s32 ys;

            if (r == 0 && c == 0)
                continue;
            y = r * 14 + 0x13;
            x = 0xA0 - cols * 60 / 2;
            xo = c * 60;
            ys = y;
            if (r >= 3) {
                if (r == 3 && c == 0) {
                    box_colour_set(col);
                    pp_results_cell_box_draw(x + xo, cols * 60, col, y, 7);
                }
                ys = y + 7;
            }
            box_colour_set(col);
            if (c > 0 && r > 0)
                box_colour_tint(col, c - 1);
            pp_results_cell_box_draw(x + xo, 0x3C, col, ys, 0xE);
        }
    }
    pp_text_depth_set(0.0f);
    justify = 1;
    justify_v = 1;
    font_lock_set(0xB);
    r = 0;
    do {
        if (cols > 0) {
            c = 0;
            do {
                s32 ys;
                const u8 *s2;

                if (r == 0 && c == 0) {
                    c++;
                    continue;
                }
                ys = r * 14 + 0x13;
                if (r >= 3)
                    ys += 7;
                s2 = NULL;
                if (r == 0) {
                    s32 x = 0xA0 - cols * 60 / 2;

                    pp_text_color_set((s32)NAT_AT(arr_801146AC, c - 1));
                    s2 = NAT_AT(players, c - 1).handle_48->object->name;
                    pp_text_ellipsize_to_width(name_buf, s2, 0x3C);
                    text_at(x + c * 60 + 0x1E, ys + 7, name_buf);
                } else {
                    if (c == 0) {
                        font_lock_set(0xC);
                        if (r == 1) {
                            pp_text_color_set(1);
                            s2 = lang_str(0x208);
                        } else if (r == 2) {
                            pp_text_color_set(1);
                            s2 = lang_str(0x354);
                        } else {
                            s2 = num;
                            pp_text_color_set(1);
                            pp_call_v(0x800B4360u, "ii", "text_sprintf", 2, pp_ai(num_addr),
                                      pp_ai(nat_be32(lang_text.strings, (u32)nat_be16(lang_text.header, 0x4A) * 4u + (u32)(r - 3) * 4u)));
                            NAT_STAGE_BYTES(num_addr, num, STUNT_NUM_LEN);
                        }
                    } else if (r == 1) {
                        s2 = num;
                        pp_text_color_set(1);
                        pp_call_v(0x800B4360u, "iii", "text_sprintf", 3, pp_ai(num_addr), pp_ai(FMT_STUNT_KEY),
                                  pp_ai((u32)NAT_AT(stunt_scores, c - 1).key));
                        NAT_STAGE_BYTES(num_addr, num, STUNT_NUM_LEN);
                    } else if (r == 2) {
                        s2 = num;
                        pp_text_color_set(1);
                        pp_call_v(0x800B4360u, "iii", "text_sprintf", 3, pp_ai(num_addr), pp_ai(FMT_STUNT_BEST),
                                  pp_ai((u32)NAT_AT(stunt_scores, c - 1).best));
                        NAT_STAGE_BYTES(num_addr, num, STUNT_NUM_LEN);
                    } else {
                        s2 = num;
                        pp_text_color_set(1);
                        pp_call_v(0x800B4360u, "iii", "text_sprintf", 3, pp_ai(num_addr), pp_ai(FMT_STUNT_TRICK),
                                  pp_ai((u32)(s32)NAT_AT(NAT_AT(stunt_scores, c - 1).hist, r - 3)));
                        NAT_STAGE_BYTES(num_addr, num, STUNT_NUM_LEN);
                    }
                    text_at((s32)((u32)c * 60u) - (s32)((u32)cols * 60u) / 2 + 0xBE, ys + 7, s2);
                }
                font_lock_set(0xB);
                c++;
            } while (c != cols);
        }
        r++;
    } while (r != STUNT_ROWS);
    pp_text_depth_set(-1.0f);
    justify_v = 3;
    justify = 0;
    nat_local_release(num);
}

/* ---- 0x80101904 ------------------------------------------------------------------------------ */
#define BATTLE_FRAME 0x168u
#define BATTLE_NUM_OFF 0x130u
#define BATTLE_NUM_LEN 0x20
#define BATTLE_COLS 3

void battle_results_draw(void)
{
    u8 col[4];
    u8 name_buf[0x20];
    u8 num[BATTLE_NUM_LEN];
    u32 num_addr;
    s32 rows = num_cars + 1;
    const u8 *s1 = NULL;
    s32 r;
    s32 c;

    memset(num, 0, sizeof num);
    num_addr = nat_frame_local(num, BATTLE_NUM_LEN, BATTLE_FRAME, BATTLE_NUM_OFF);
    NAT_LOAD_BYTES(num_addr, num, BATTLE_NUM_LEN);
    memset(name_buf, 0, sizeof name_buf);
    if (rows > 0) {
        for (r = 0; r != rows; r++)
            for (c = 0; c != BATTLE_COLS; c++) {
                if (r == 0 && c == 0)
                    continue;
                box_colour_set(col);
                if (c > 0 && r > 0)
                    box_colour_tint(col, NAT_AT(team_table, NAT_AT(slots_80143F54_s1, r - 1).player));
                pp_results_cell_box_draw(c * 60 + 0x46, 0x3C, col, r * 14 + 0x24, 0xE);
            }
    }
    pp_text_depth_set(0.0f);
    justify = 1;
    justify_v = 1;
    font_lock_set(0xB);
    if (rows <= 0) {
        pp_text_depth_set(-1.0f);
        justify_v = 3;
        justify = 0;
        nat_local_release(num);
        return;
    }
    for (r = 0; r != rows; r++)
        for (c = 0; c != BATTLE_COLS; c++) {
            if (r == 0 && c == 0)
                continue;
            if (c == 0) {
                s32 y = (s16)(r * 14 + 0x2B);
                s32 v;

                font_lock_set(0xB);
                v = NAT_AT(slots_80143F54_s1, r - 1).player;
                if (v < num_humans) {
                    pp_text_color_set((s32)NAT_AT(arr_801146AC, NAT_AT(team_table, v)));
                    s1 = NAT_AT(players, v).handle_48->object->name;
                } else {
                    s1 = (const u8 *)nat_ptr(STR_BLANK_NAME);
                    pp_text_color_set(4);
                }
                pp_text_ellipsize_to_width(name_buf, s1, 0x3C);
                text_at(0x64, y, name_buf);
                continue;
            }
            if (r == 0) {
                if (c == 1) {
                    pp_text_color_set(1);
                    s1 = lang_str(0x208);
                } else if (c == 2) {
                    pp_text_color_set(1);
                    s1 = lang_str(0x30);
                }
            } else {
                s32 n = 0;

                s1 = num;
                if (c == 1) {
                    s32 v = NAT_AT(slots_80143F54_s1, r - 1).player;

                    n = game_car[NAT_AT(players, v).raw_0].pl_3a3;
                } else if (c == 2) {
                    if (num_humans > 0) {
                        s32 k;
                        s32 v = NAT_AT(slots_80143F54_s1, r - 1).player;

                        for (k = 0; k < num_humans; k++) {
                            s32 e = NAT_AT(score_grid, v + 4 * k);

                            n += e < 0 ? -e : e;
                        }
                    }
                }
                pp_text_color_set(1);
                pp_call_v(0x800B4360u, "iii", "text_sprintf", 3, pp_ai(num_addr), pp_ai(FMT_NUMBER), pp_ai((u32)n));
                NAT_STAGE_BYTES(num_addr, num, BATTLE_NUM_LEN);
            }
            text_at(c * 60 + 0x64, r * 14 + 0x2B, s1);
        }
    pp_text_depth_set(-1.0f);
    justify_v = 3;
    justify = 0;
    nat_local_release(num);
}

#define RET0 PPRet r; memset(&r, 0, sizeof r)
static PPRet t_msg(const PPArg *a) { RET0; (void)a; msg_box_draw(); return r; }
static PPRet t_hs(const PPArg *a) { RET0; hs_entry_draw((s32)a[0].v.i); return r; }
static PPRet t_stunt(const PPArg *a) { RET0; (void)a; stunt_results_draw(); return r; }
static PPRet t_battle(const PPArg *a) { RET0; (void)a; battle_results_draw(); return r; }
static const PPPortInfo e_800B438C = { "pause_msg_box_update", 0x800B438Cu, "", 'v', 32, t_msg, 'h' };
static const PPPortInfo e_80104704 = { "highscore_name_entry_draw", 0x80104704u, "i", 'v', 32, t_hs, 'h' };
static const PPPortInfo e_80102448 = { "results_stunts_table_draw", 0x80102448u, "", 'v', 32, t_stunt, 'h' };
static const PPPortInfo e_80101904 = { "results_standings_battle_draw", 0x80101904u, "", 'v', 32, t_battle, 'h' };
const PPPortInfo *const fe10_ptend_entries[] = { &e_800B438C, &e_80104704, &e_80102448, &e_80101904, NULL };

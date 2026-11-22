/*
 * fe10_ptres — main-image drawers of the results screen: the race standings table and the lap times table.
 *
 * results_standings_race_draw (0x80100E58) draws the race standings table and results_laptimes_draw (0x80102F30) the lap times page. Both draw their text under the display
 * lock (font_locked) and fill their cells with results_cell_box_draw.
 *
 * ROM: 0x80100E58 (2732 bytes)  results_standings_race_draw
 * ROM: 0x80102F30 (3560 bytes)  results_laptimes_draw
 *
 * Native: the player of a row is slots_80143F54_s1[row - 1].player, the laps a car has done lap_index[], its times game_car[].fintime / best_lap[] / lap_times[].t[], the
 * names the strings inside the note object a player's handle names (players[i].handle_48->object->name), the colours the table arr_801146AC; the cell colour (4 bytes), the
 * name and the number text are local arrays. The lap page picks its table by the game mode as results_menu_draw does (modes 0, 2, 3 and 5 the lap times, 4 the stunt table,
 * 6 the kills table, the others draw nothing). The stunt table is a function of fe10_ptend (still a registry call).
 */
#include "fe10_pt_text.h"

/* the stunt-mode table of fe10_ptend (lane L04) */
#define stunt_table_draw() results_stunts_table_draw()
void pp_results_kills_table_draw(void);

s32 pp_results_laptimes_draw(const Blit *task);
void pp_results_standings_race_draw(void);

#define CELL_W 60
#define NAME_LEN 128
#define NUM_LEN 40

/* the character slot of the local human: the player whose car decides whether the place column shows */
static u8 local_player_car(void) { return unk_801543D4; }

/* the number of car slots of the race */
static s16 slot_count(void) { return track_801527A4.nslots; }

/* the colour bytes of a standings cell: {0,0,0,0xC0}, tinted by the player's team for row, col > 0 */
static void cell_colour(u8 c[4], s32 tint, s32 team)
{
    c[0] = 0;
    c[1] = 0;
    c[2] = 0;
    c[3] = 0xC0;
    if (!tint)
        return;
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

/* the name a player's handle holds */
static const u8 *player_name(s32 player)
{
    return NAT_AT(players, player).handle_48->object->name;
}

/* results_standings_race_draw @ 0x80100E58 */
void pp_results_standings_race_draw(void)
{
    u8 colour[4];
    u8 name[NAME_LEN];
    u8 number[NUM_LEN];
    const u8 *text = NULL;
    s32 rows = num_humans + 1;
    s32 cols;
    s32 r;
    s32 c;

    memset(colour, 0, sizeof colour);
    memset(name, 0, sizeof name);
    memset(number, 0, sizeof number);
    nat_local_addr(name, sizeof name);
    nat_local_addr(number, sizeof number);
    if (slot_count() == 1)
        cols = 3;
    else if (game_mode != 3)
        cols = 4;
    else
        cols = NAT_AT(game_car, local_player_car()).place_locked_EF != 0 ? 4 : 3;
    /* pass 1: the background boxes */
    for (r = 0; r < rows; r++)
        for (c = 0; c < cols; c++) {
            s32 x;
            s32 y;

            if (r == 0 && c == 0)
                continue;
            x = 0xA0 - cols * CELL_W / 2;
            y = r * 14 + 0x24;
            cell_colour(colour, c > 0 && r > 0, c > 0 && r > 0 ? NAT_AT(slots_80143F54_s1, r - 1).player : 0);
            pp_results_cell_box_draw(x + c * CELL_W, CELL_W, colour, y, 0xE);
        }
    pp_text_depth_set(0.0f);
    justify = 1;
    justify_v = 1;
    font_locked(0xB);
    for (r = 0; r < rows; r++) {
        for (c = 0; c < cols; c++) {
            if (r == 0 && c == 0)
                continue;
            if (c == 0) {
                s32 y = (s16)(r * 14 + 0x2B);
                s32 x = 0xA0 - cols * CELL_W / 2;
                s32 player;

                font_locked(0xB);
                player = NAT_AT(slots_80143F54_s1, r - 1).player;
                if (player < num_humans) {
                    pp_text_color_set((s32)NAT_AT(arr_801146AC, player));
                    text = player_name(NAT_AT(slots_80143F54_s1, r - 1).player);
                } else {
                    text = rom_text(0x8012031Cu);      /* the name of a computer player */
                    pp_text_color_set(4);
                }
                pp_text_ellipsize_to_width(name, text, 0x3C);
                pp_text_draw((s16)(x + 0x1E), (s16)y, name);
                continue;
            }
            if (r == 0) {
                font_locked(0xB);
                pp_text_color_set(1);
                if (c == 1)
                    text = lang_string(0x340);
                else if (c == 2)
                    text = lang_string(0x348);
                else if (c == 3)
                    text = lang_string(0x58);
            } else if (c == 1) {
                s32 p = NAT_AT(slots_80143F54_s1, r - 1).player;

                if (total_laps == NAT_AT(lap_index, p)) {
                    text = number;
                    font_locked(3);
                    pp_text_color_set(1);
                    text_time(number, rom_text(0x80120324u), NAT_AT(game_car, p).fintime);
                } else {
                    font_locked(0xB);
                    pp_text_color_set(1);
                    text = lang_string(0x35C);
                }
            } else if (c == 2) {
                s32 p = NAT_AT(slots_80143F54_s1, r - 1).player;

                if (NAT_AT(lap_index, p) != 0) {
                    text = number;
                    font_locked(3);
                    pp_text_color_set(1);
                    text_time(number, rom_text(0x80120334u), NAT_AT(best_lap, p));
                } else {
                    font_locked(0xB);
                    pp_text_color_set(1);
                    text = lang_string(0x35C);
                }
            } else if (c == 3) {
                s32 p = NAT_AT(slots_80143F54_s1, r - 1).player;
                s32 car = NAT_AT(cars, p).slot_7C6;
                s32 place = NAT_AT(game_car, car).place_EE;

                font_locked(0xB);
                pp_text_color_set(1);
                text = lang_label(0x6C, (u32)place);
            }
            pp_text_draw((s16)(c * CELL_W - cols * CELL_W / 2 + 0xBE), (s16)(r * 14 + 0x2B), text);
        }
    }
    pp_text_depth_set(-1.0f);
    justify_v = 3;
    justify = 0;
    nat_local_release(number);
    nat_local_release(name);
}

/* the colour bytes of a lap-table cell: {0,0,0,0xC0}, tinted by the column's player col - 1 */
static void lap_colour(u8 c[4], s32 col, s32 row)
{
    s32 v;

    c[0] = 0;
    c[1] = 0;
    c[2] = 0;
    c[3] = 0xC0;
    if (col <= 0 || row <= 0)
        return;
    if (col == 1) {
        c[2] = 0x80;
        return;
    }
    v = col - 1;
    if (v == 1)
        c[0] = 0x80;
    else if (v == 2) {
        c[1] = 0x80;
        c[0] = 0x80;
    } else if (v == 3)
        c[1] = 0x80;
}

/* the lap-time table body (rows: header, race time, best lap, then one per lap; columns: label, then one per human player) */
static void lap_table(void)
{
    u8 colour[4];
    u8 name[NAME_LEN];
    u8 number[NUM_LEN];
    const u8 *text = NULL;
    s32 rows = total_laps + 3;
    s32 cols = num_humans + 1;
    s32 row;
    s32 col;

    memset(colour, 0, sizeof colour);
    memset(name, 0, sizeof name);
    memset(number, 0, sizeof number);
    nat_local_addr(name, sizeof name);
    nat_local_addr(number, sizeof number);
    for (row = 0; row < rows; row++)
        for (col = 0; col < cols; col++) {
            s32 y;
            s32 w;
            s32 left;
            s32 x;

            if (row == 0 && col == 0)
                continue;
            y = row * 16 - rows * 16 / 2 + 0x6E;
            w = cols * CELL_W;
            left = 0xA0 - w / 2;
            x = col * CELL_W;
            if (row >= 3) {
                if (row == 3 && col == 0) {
                    colour[0] = 0;
                    colour[1] = 0;
                    colour[2] = 0;
                    colour[3] = 0xC0;
                    pp_results_cell_box_draw(left + x, w, colour, y, 8);
                }
                y = y + 8;
            }
            lap_colour(colour, col, row);
            pp_results_cell_box_draw(left + x, CELL_W, colour, y, 0x10);
        }
    pp_text_depth_set(0.0f);
    justify = 1;
    justify_v = 1;
    font_locked(0xB);
    if (rows > 0) {
        for (row = 0; row != rows; row++)
            for (col = 0; col < cols; col++) {
                s32 y;

                if (row == 0 && col == 0)
                    continue;
                y = row * 16 - rows * 16 / 2 + 0x6E;
                if (row >= 3)
                    y = y + 8;
                if (row == 0) {
                    s32 left = 0xA0 - cols * CELL_W / 2;

                    font_locked(0xB);
                    pp_text_color_set((s32)NAT_AT(arr_801146AC, col - 1));
                    text = player_name(col - 1);
                    pp_text_ellipsize_to_width(name, text, 0x3C);
                    pp_text_draw((s16)(left + col * CELL_W + 0x1E), (s16)(y + 8), name);
                    continue;
                }
                if (col == 0) {
                    font_locked(0xB);
                    if (row == 1) {
                        pp_text_color_set(1);
                        text = lang_string(0x340);
                    } else if (row == 2) {
                        pp_text_color_set(1);
                        text = lang_string(0x348);
                    } else {
                        RdlArg args[] = { RDL_I(row - 2), RDL_END };

                        text = number;
                        pp_text_color_set(1);
                        pp_text_sprintf(number, lang_string(0x334), args);
                    }
                } else {
                    u32 car = player_first_byte(col - 1);
                    f32 t = 0.0f;
                    const u8 *fmt = NULL;
                    int ok;

                    if (row == 1) {
                        ok = total_laps == NAT_AT(lap_index, car);
                        if (ok) {
                            t = NAT_AT(game_car, car).fintime;
                            fmt = rom_text(0x80120360u);
                        }
                    } else if (row == 2) {
                        ok = NAT_AT(lap_index, car) != 0;
                        if (ok) {
                            t = NAT_AT(best_lap, col - 1);
                            fmt = rom_text(0x80120370u);
                        }
                    } else {
                        ok = row - 3 < NAT_AT(lap_index, car);
                        if (ok) {
                            t = NAT_AT(NAT_AT(lap_times, col - 1).t, row - 3);
                            fmt = rom_text(0x80120380u);
                        }
                    }
                    if (ok) {
                        text = number;
                        font_locked(3);
                        pp_text_color_set(1);
                        text_time(number, fmt, t);
                    } else {
                        font_locked(0xB);
                        pp_text_color_set(1);
                        text = lang_string(0x35C);
                    }
                }
                pp_text_draw((s16)(col * CELL_W - cols * CELL_W / 2 + 0xBE), (s16)(y + 8), text);
            }
    }
    nat_local_release(number);
    nat_local_release(name);
}

/* results_laptimes_draw @ 0x80102F30: the results page callback (the argument is the page's task record; returns 1) */
s32 pp_results_laptimes_draw(const Blit *task)
{
    (void)task;
    if (results_menu.mode == 1) {
        pp_results_menu_draw();
        return 1;
    }
    if (results_menu.mode != 2)
        return 1;
    switch (game_mode) {
    case 0: case 2: case 3: case 5:
        lap_table();
        pp_text_depth_set(-1.0f);
        justify_v = 3;
        justify = 0;
        break;
    case 4:
        stunt_table_draw();
        break;
    case 6:
        pp_results_kills_table_draw();
        break;
    default:
        break;
    }
    return 1;
}

static PPRet pp_thunk_results_standings_race_draw(const PPArg *a)
{
    PPRet r;

    memset(&r, 0, sizeof r);
    (void)a;
    pp_results_standings_race_draw();
    return r;
}

static PPRet pp_thunk_results_laptimes_draw(const PPArg *a)
{
    PPRet r;

    memset(&r, 0, sizeof r);
    r.i = (u32)pp_results_laptimes_draw((const Blit *)nat_map_host(a[0].v.i));
    return r;
}

static const PPPortInfo pp_info_results_laptimes_draw = { "results_laptimes_draw", 0x80102F30u, "i", 'i', 32, pp_thunk_results_laptimes_draw, 'h' };
static const PPPortInfo pp_info_results_standings_race_draw = { "results_standings_race_draw", 0x80100E58u, "", 'v', 32, pp_thunk_results_standings_race_draw, 'h' };
const PPPortInfo *const fe10_ptres_entries[] = { &pp_info_results_standings_race_draw, &pp_info_results_laptimes_draw, NULL };

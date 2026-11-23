/*
 * GetHighScoreName — one player's high-score name entry.
 *
 * Reads the player's controller words (repeat, pressed) to move through the letter grid and edit the name in the entry buffers (entry_names, name_entry, name_entry_source, name_cursor), with the
 * usual sounds, and checks the name with FilterBadChars; the entry times out when the deadline passes. When it is accepted the name is added to the name table (name_table_find_or_add).
 *
 * ROM: 0x800F207C (1684 bytes)
 * Native: the player's controller record is players[player] (its repeat word at +0xC, its edge word at +4, its port the byte at +1); the grid cell is name_entry[player].cell (0 .. 53: nine
 * letters a row, six rows, the charset string name_entry_80117420.charset names; -1 end, -2 delete, -3 space), the cursor name_cursor[player], the name entry_names[player] (13 bytes: the
 * byte before the first character, read when the cursor is 0, is the last byte of the previous player's name, or for player 0 the byte entry_names_guard); the accepted name's table index goes to
 * port_name_index[port] and name_entry_source[player], and into the results of the rows the player won (rank_ids[records_group].id[row * 5 + place] where places[row].slot[place] is the player).
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "native/rank_id.h"
#include "boot/boot_vi.h"
void pp_menu_input_sound_updown(s32 arg0);
void pp_menu_input_sound_leftright(s32 arg0);
void pp_menu_input_sound_play(s32 arg0);
u8 pp_FilterBadChars(u8 *name);
s16 pp_name_table_find_or_add(const u8 *name);

void pp_GetHighScoreName(s32 player);

#define NAME_LEN 13
#define CHARSET_LEN 54

/* byte `idx` of the name of `player`: -1 is the byte before it (the last byte of the previous entry, for player 0 the byte entry_names_guard) */
static u8 name_byte(s32 player, s32 idx)
{
    if (idx == -1)
        return player == 0 ? entry_names_guard : NAT_AT(entry_names, player - 1).chars[NAME_LEN - 1];
    return NAT_AT(NAT_AT(entry_names, player).chars, idx);
}

/* the letter of grid cell `cell`: the charset string name_entry_80117420.charset names, 54 letters */
static u8 charset_at(s32 cell)
{
    return name_entry_80117420.charset[nat_index(cell, CHARSET_LEN, __LINE__)];
}

void pp_GetHighScoreName(s32 player)
{
    PlayerRec *input = &NAT_AT(players, player);
    s16 *cell = &NAT_AT(name_entry, player).cell;
    s16 *cursor = &NAT_AT(name_cursor, player);
    u8 *name = NAT_AT(entry_names, player).chars;
    s32 row, place;

    if (input->repeat & 1024) {
        pp_menu_input_sound_updown(input->repeat);
        if (*cell == -1)
            *cell = 52;
        else if (*cell == -2)
            *cell = 49;
        else if (*cell == -3)
            *cell = 46;
        else if (*cell < 3)
            *cell = -3;
        else if (*cell < 6)
            *cell = -2;
        else if (*cell < 9)
            *cell = -1;
        else
            *cell = (s16)(*cell - 9);
    } else if (input->repeat & 2048) {
        pp_menu_input_sound_updown(input->repeat);
        if (*cell == -1)
            *cell = 7;
        else if (*cell == -2)
            *cell = 4;
        else if (*cell == -3)
            *cell = 1;
        else if (*cell < 45)
            *cell = (s16)(*cell + 9);
        else if (*cell < 48)
            *cell = -3;
        else if (*cell < 51)
            *cell = -2;
        else
            *cell = -1;
    } else if (input->repeat & 4096) {
        pp_menu_input_sound_leftright(input->repeat);
        if (*cell == -1)
            *cell = -2;
        else if (*cell == -2)
            *cell = -3;
        else if (*cell == -3)
            *cell = -1;
        else if (pp_rem_s32(*cell, 9) == 0)
            *cell = (s16)(*cell + 8);
        else
            *cell = (s16)(*cell - 1);
    } else if (input->repeat & 8192) {
        pp_menu_input_sound_leftright(input->repeat);
        if (*cell == -1)
            *cell = -3;
        else if (*cell == -2)
            *cell = -1;
        else if (*cell == -3)
            *cell = -2;
        else if (pp_rem_s32(*cell, 9) == 8)
            *cell = (s16)(*cell - 8);
        else
            *cell = (s16)(*cell + 1);
    }
    if ((input->edge & 3) || viDeadlinePassed()) {
        pp_menu_input_sound_play(input->edge);
        if ((input->edge & 1) || viDeadlinePassed())
            *cell = -1;
        if (*cell == -2) {
            if (*cursor > 0) {
                *cursor = (s16)(*cursor - 1);
                NAT_AT(NAT_AT(entry_names, player).chars, *cursor) = 0;
            }
        } else if (*cell == -1) {
            s32 idx;

            while (name_byte(player, *cursor - 1) == 32) {
                *cursor = (s16)(*cursor - 1);
                NAT_AT(NAT_AT(entry_names, player).chars, *cursor) = 0;
            }
            pp_FilterBadChars(name);
            NAT_AT(new_aux, player).flag = 0;
            idx = (s16)pp_name_table_find_or_add(name);
            NAT_AT(port_name_index, input->port) = idx;
            NAT_AT(name_entry_source, player).owner = rank_id_name_row(idx);
            for (row = 0; row < 3; row++) {
                for (place = 0; place < 5; place++) {
                    if (NAT_AT(places, row).slot[place] == player)
                        NAT_AT(rank_ids, results_80142528.records_group).id[row * 5 + place] = NAT_AT(name_entry_source, player).owner;
                }
            }
        } else if (*cursor < 12 && (*cell != -3 || *cursor > 0)) {
            if (*cell == -3)
                NAT_AT(NAT_AT(entry_names, player).chars, *cursor) = 32;
            else
                NAT_AT(NAT_AT(entry_names, player).chars, *cursor) = charset_at(*cell);
            *cursor = (s16)(*cursor + 1);
            NAT_AT(NAT_AT(entry_names, player).chars, *cursor) = 0;
            if (*cursor == 12)
                *cell = -1;
        }
    } else if (input->edge & 4) {
        pp_menu_input_sound_play(input->edge);
        if (*cursor > 0) {
            *cursor = (s16)(*cursor - 1);
            NAT_AT(NAT_AT(entry_names, player).chars, *cursor) = 0;
        }
    }
}

PPRet pp_thunk_GetHighScoreName(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_GetHighScoreName((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_GetHighScoreName = { "GetHighScoreName", 0x800F207Cu, "i", 'v', 32, pp_thunk_GetHighScoreName, 'g' };

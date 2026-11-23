/*
 * ctrl_map_entry_valid — tests whether the control-binding slot under a player's cursor may be changed.
 *
 * `car` is the player index. The slot is the entry at the player's board cursor of that player's ten-byte binding row (the row of the
 * player's port). It is valid when the entry is not 23, the entry's kind is marked bindable in ctrl_kind_bindable, slot 2 (idx == 2)
 * holds 25 or 19 (stick kinds), and slots from 3 up are not set to 19 or 25 (stick kinds are only allowed on the first three slots).
 * Returns 1 or 0. The binding rows are taken as one table (ControlRows). Never called in the 22 recorded sessions.
 *
 * ROM: 0x800D8078 (220 bytes)
 */
#include "native/nat_idx.h"
#include "native/types.h"


typedef struct ControlRows {
    s8 b[50];   /* the binding kind of each of the ten slots of each row: row r, entry k at b[10 * r + k] */
} ControlRows;

s32 ctrl_map_entry_valid(s8 car, const ControlRows *rows);

s32 ctrl_map_entry_valid(s8 car, const ControlRows *rows)
{
    s32 base = players[NAT_IDX(car, 4)].port * 10;
    s16 idx = player_board_cursor[NAT_IDX(car, 4)];
    const s8 *row = &rows->b[NAT_IDX(base, 50)];
    s32 kind = rows->b[NAT_IDX(base + idx, 50)];
    return kind != 23 && ctrl_kind_bindable[NAT_IDX(kind, 28)] == 1 && (idx != 2 || row[2] == 25 || row[2] == 19) &&
           (idx < 3 || (kind != 19 && kind != 25));
}

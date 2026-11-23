/*
 * ctrl_map_entry_valid — tests whether the control-binding slot under a player's cursor may be changed.
 *
 * car is the player index. The slot is entry idx = 0x8014A0F8[car] of that player's ten-byte binding row
 * (ctrl_config + 10 * selector). It is valid when the entry is not 23, the entry's kind has the "assignable"
 * mark in the byte table at 0x80114060, slot 2 (idx == 2) holds 25 or 19 (stick kinds), and slots from 3 up
 * are not set to 19 or 25 (stick kinds are only allowed on the first three slots). Returns 1 or 0.
 *
 * ROM: 0x800D8078 (220 bytes)
 *
 * Native: the binding rows (5 rows of 10 bytes at ctrl_config) are one table in the game, but the model cuts them across
 * ctrl_config (the steer kind of each row) and bytes of a larger placeholder block, so the function takes the table as the typed
 * shape ControlRows; the registry thunk reads it from the image and the caller passes the table once the model keeps it
 * whole. Never called in the 22 sessions: no recorded cases.
 */
#include "pp_rt.h"
#include "native/nat_idx.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_thunk_buf.h"

#undef ctrl_map_entry_valid   /* rom_calls.h names every ROM function as a call macro; this file defines it */

typedef struct ControlRows {
    s8 b[50];   /* row r, entry k at b[10 * r + k]: the binding kind of each of the ten slots */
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

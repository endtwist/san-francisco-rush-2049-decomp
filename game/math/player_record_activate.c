/*
 * player_record_activate — activates a slot in the player table.
 *
 * `player` is the slot, `force` forces it. Without the force flag nothing happens
 * unless the slot's port is 5 and bit 0 of its pad_edge_latched word is set. It then
 * stores the slot number in the record's port, copies the player's input words (cur,
 * edge, repeat) and the two stick values into the record, and calls
 * pp_player_state_set(slot, 1). A slot past the four records reads and writes what the original's address names past each table (ARRAY_AT).
 *
 * ROM: 0x800FD7E8 (244 bytes)
 */
#include "native/types.h"
#include "native/array_bounds.h"
#include "input/pad_homes.h"

void pp_player_state_set(s32 player, s32 value);
void pp_player_record_activate(u32 player, s32 force);

void pp_player_record_activate(u32 player, s32 force)
{
    PlayerRec *record;
    u32 *edge_latched;

    record = &ARRAY_AT(players, player);
    edge_latched = &ARRAY_AT(pad_edge_latched, player);
    if (force == 0) {
        if (record->port != 5)
            return;
        if (!(*edge_latched & 1))
            return;
    }
    record->port = (u8)player;
    record->cur = pad_p1_cur(player);
    record->edge = *edge_latched;
    record->repeat = ARRAY_AT(repeat, player).buttons;
    record->sx = pad_axis_h(player);
    record->sy = pad_axis_v(player);
    pp_player_state_set((s32)(player & 255), 1);
}

/*
 * player_record_activate — activates a slot in the player table.
 *
 * `arg0` is the slot, `arg1` forces it. Without the force flag nothing happens unless
 * the slot's field at +1 is 5 and bit 0 of the per-slot word at 0x80156998 is set.
 * It then writes the slot number to byte +1 of the slot's record in the table at
 * 0x8014A118 (76-byte entries), copies words from the arrays at 0x80156978,
 * 0x80156998 and 0x80143A00 and two floats from 0x80156958 into the record, and
 * calls player_state_set(slot, 1).
 *
 * ROM: 0x800FD7E8 (244 bytes)
 * Native: the player table is players[4]; the per-player input words at 0x80156978 and the stick pairs at 0x80156958 sit in different blocks of the model (no array root), so player_cur_get() and player_stick_get() pick the member by index; the slot byte at +1 is PlayerRec.port.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "rom_calls.h"

void pp_player_record_activate(u32 player, s32 force);

/* The four-element input words the model keeps in different blocks: the model has no array root for them, so each is picked by player index. */
static u32 player_cur_get(u32 player)
{
    switch (player) {
    case 0: return p1_cur[0].buttons;                   /* 0x80156978 */
    case 1: return track_801527A4.flags_a;              /* 0x8015697C */
    case 2: return (u32)unk_801551EC.unk_1794;          /* 0x80156980 */
    case 3: return (u32)unk_801551EC.unk_1798;          /* 0x80156984 */
    }
    pp_fault("player index out of range", player);
    return 0;
}

/* The two stick floats of a player (pairs from 0x80156958). */
static void player_stick_get(u32 player, f32 *x, f32 *y)
{
    switch (player) {
    case 0: *x = track_801527A4.unk_0_41B4; *y = track_801527A4.unk_4_41B8; return;
    case 1: case 2: case 3: *x = unk_801551EC.unk_1774[2 * (player - 1)]; *y = unk_801551EC.unk_1774[2 * (player - 1) + 1]; return;
    }
    pp_fault("player index out of range", player);
}

/* Fills the record of player `player` from the per-player input words and calls player_state_set(player, 1); without `force` nothing happens unless the record's slot byte is 5 and bit 0 of its word in unk_80156998 is set. */
void pp_player_record_activate(u32 player, s32 force)
{
    PlayerRec *record;
    u32 *word;
    f32 stick_x, stick_y;
    if (player >= 4)
        pp_fault("player index out of range", player);
    record = &players[player];
    word = &unk_80156998[player];
    if (force == 0) {
        if (record->port != 5)
            return;
        if (!(*word & 1))
            return;
    }
    record->port = (u8)player;
    record->cur = player_cur_get(player);
    record->edge = *word;
    record->repeat = repeat[player].buttons;
    player_stick_get(player, &stick_x, &stick_y);
    record->sx = stick_x;
    record->sy = stick_y;
    player_state_set((s32)(player & 255), 1);
}

PPRet pp_thunk_player_record_activate(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_player_record_activate(a[0].v.i, (s32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_player_record_activate = { "player_record_activate", 0x800FD7E8u, "ii", 'v', 32, pp_thunk_player_record_activate, 'g' };

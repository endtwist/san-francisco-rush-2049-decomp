/*
 * attract_slots_setup — fills the player slots for a demo race.
 *
 * Stores the owner in track_index and a player count of 6 (track_state_block.nslots), and sets the six slot records (slots[0..5]) to owner, ordinal 0..5 and flags 0xB0. It then advances the demo track
 * number (attract_demo_track, wrapping at 6) and stores it in the first player record and views[0].player, and sets unlock_tires[4].item0_0_ to 2.
 *
 * ROM: 0x800EC190 (224 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"

void pp_attract_slots_setup(s8 owner);

void pp_attract_slots_setup(s8 owner)
{
    s16 i;
    s16 v;

    track_index = owner;
    track_state_block.nslots = 6;
    for (i = 0; i < 6; i++)
        {
            slots[i].kind = 0;
            slots[i].start_place = (u8)i;
            slots[i].track = track_index;
            slots[i].flags_6_ = 176;
        }
    v = (s16)(attract_demo_track + 1);
    if (v >= 6)
        {
            v = 0;
        }
    players[0].car_slot = (u8)v;
    views[0].player = (s8)v;
    catchup_mode = 2; /* byte 4 of the unlock_tires rows: the catch-up mode, 0x80150F14 */
    attract_demo_track = v;
}

PPRet pp_thunk_attract_slots_setup(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_attract_slots_setup((s8)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_attract_slots_setup = { "attract_slots_setup", 0x800EC190u, "i", 'v', 32, pp_thunk_attract_slots_setup, 'g' };

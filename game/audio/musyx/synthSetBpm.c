/*
 * synthSetBpm — MusyX: sets a MIDI set's tempo.
 *
 * Stores the tick rate bpm * 8 * 1536 / 240 in the table at 0x8004FA20; set
 * 255 uses slot 8.
 *
 * ROM: 0x80019A60 (72 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat_bounds.h"

void pp_synthSetBpm(u32 value, u8 index);

void pp_synthSetBpm(u32 value, u8 index)
{
    if (index == 255) {
        index = 8;
    }
    NAT_AT(synth_tick_rate, index).rate = pp_div_u32(value * 8 * 1536, 240);
}

PPRet pp_thunk_synthSetBpm(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_synthSetBpm(a[0].v.i, (u8)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_synthSetBpm = { "synthSetBpm", 0x80019A60u, "ii", 'v', 32, pp_thunk_synthSetBpm, 'g' };

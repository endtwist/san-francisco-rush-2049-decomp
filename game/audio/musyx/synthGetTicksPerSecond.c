/*
 * synthGetTicksPerSecond — MusyX: returns the sequencer tick rate (the table
 * at 0x8004FA20) for the MIDI set of voice state `state`; set 255 uses slot
 * 8.
 *
 * ROM: 0x80019AA8 (44 bytes)
 */
#include "pp_rt.h"
#include "state.h"

u32 pp_synthGetTicksPerSecond(u32 state);

u32 pp_synthGetTicksPerSecond(u32 state)
{
    {
        return LD(synth_tick_rate, pp_ld_u8(state + 75 * 1u) == 255 ? 8 : (s32)pp_ld_u8(state + 75 * 1u), rate);
    }
}

PPRet pp_thunk_synthGetTicksPerSecond(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_synthGetTicksPerSecond(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_synthGetTicksPerSecond = { "synthGetTicksPerSecond", 0x80019AA8u, "i", 'i', 32, pp_thunk_synthGetTicksPerSecond, 'g' };

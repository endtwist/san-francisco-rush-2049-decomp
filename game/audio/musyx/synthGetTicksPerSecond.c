/*
 * synthGetTicksPerSecond — MusyX: returns the sequencer tick rate (the table
 * at 0x8004FA20) for the MIDI set of voice state `state`; set 255 uses slot
 * 8.
 *
 * ROM: 0x80019AA8 (44 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "rom_calls.h"
#include "musyx_native.h"

u32 pp_synthGetTicksPerSecond(VoiceState *state);

u32 pp_synthGetTicksPerSecond(VoiceState *state)
{
    return NAT_AT(synth_tick_rate, state->set == 255 ? 8 : (s32)state->set).rate;
}

PPRet pp_thunk_synthGetTicksPerSecond(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_synthGetTicksPerSecond((VoiceState *)nat_ptr(a[0].v.i));
    return r;
}
const PPPortInfo pp_info_synthGetTicksPerSecond = { "synthGetTicksPerSecond", 0x80019AA8u, "i", 'i', 32, pp_thunk_synthGetTicksPerSecond, 'g' };

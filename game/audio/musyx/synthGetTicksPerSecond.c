/*
 * synthGetTicksPerSecond — MusyX: returns the sequencer tick rate (synth_tick_rate) for the MIDI set of voice state `state`; set 255 uses slot
 * 8.
 *
 * ROM: 0x80019AA8 (44 bytes)
 */
#include "native/types.h"
#include "native/nat_bounds.h"

u32 pp_synthGetTicksPerSecond(VoiceState *state);

u32 pp_synthGetTicksPerSecond(VoiceState *state)
{
    return NAT_AT(synth_tick_rate, state->set == 255 ? 8 : (s32)state->set).rate;
}

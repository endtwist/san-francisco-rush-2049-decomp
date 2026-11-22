/*
 * synthSetMusicVolumeType — MusyX: sets the type byte of fader group
 * `channel` (40-byte records from 0x8004F300) if the engine is running.
 *
 * ROM: 0x8001C19C (60 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "rom_calls.h"
#include "musyx_native.h"

void pp_synthSetMusicVolumeType(u8 channel, u8 value);

void pp_synthSetMusicVolumeType(u8 channel, u8 value)
{
    if (snd_engine.initialized) {
        NAT_AT(synth_channels, channel).type = value;
    }
}

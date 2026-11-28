/*
 * synthSetMusicVolumeType — MusyX: sets the type byte of fader group
 * `channel` (synth_channels) if the engine is running.
 *
 * ROM: 0x8001C19C (60 bytes)
 */
#include "native/types.h"
#include "native/array_bounds.h"
#include "musyx.h"


void synthSetMusicVolumeType(u8 channel, u8 value)
{
    if (snd_engine.initialized) {
        ARRAY_AT(synth_channels, channel).type = value;
    }
}

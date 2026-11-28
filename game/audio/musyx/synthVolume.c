/*
 * synthVolume — MusyX: starts a volume fade on fader groups.
 *
 * Fades to `volume` over `time` milliseconds (at least 1). `vGroup` selects
 * one group, or a class: 255 all groups of type 0 and 1, 253 type 0, 254
 * type 1, 250 type 2, 251 type 3, 252 types 2 and 3. A single group also
 * records `seqMode` and `seqId` so the sequencer can act when the fade ends;
 * the class forms clear the sequence id.
 *
 * ROM: 0x8001B9F8 (960 bytes)
 */
#include "native/types.h"
#include "native/array_bounds.h"
#include "musyx.h"


/* start a fade of one channel to `volume` (8.16) over `ticks` (`time` is the step divisor the original used) */
static void synth_channel_fade(ChannelState *channel, u8 volume, u16 time, u32 ticks)
{
    channel->target = (u32)(volume << 16);
    channel->time = ticks;
    channel->delta = pp_div_s32((s32)(channel->target - channel->volume), time);
}

void synthVolume(u8 volume, u16 time, u8 vGroup, u8 seqMode, u32 seqId)
{
    u32 ticks;
    s32 i;
    u8 type;
    if (time == 0) {
        ++time;
    }
    ticks = time;
    sndConvertMs(&ticks);
    switch ((s32)vGroup) {
    case 255:
        for (i = 0; i < 32; ++i) {
            if (ARRAY_AT(synth_channels, i).type == 0 || ARRAY_AT(synth_channels, i).type == 1) {
                synth_channel_fade(&ARRAY_AT(synth_channels, i), volume, time, ticks);
                ARRAY_AT(synth_channels, i).seqId = 0xFFFFFFFFu;
            }
        }
        return;
    case 252:
        for (i = 0; i < 32; ++i) {
            if (ARRAY_AT(synth_channels, i).type == 2 || ARRAY_AT(synth_channels, i).type == 3) {
                synth_channel_fade(&ARRAY_AT(synth_channels, i), volume, time, ticks);
                ARRAY_AT(synth_channels, i).seqId = 0xFFFFFFFFu;
            }
        }
        return;
    case 250:
    case 251:
    case 253:
    case 254:
        type = (u8)(vGroup == 250 ? 2 : vGroup == 251 ? 3 : vGroup == 253 ? 0 : 1);
        for (i = 0; i < 32; ++i) {
            if (ARRAY_AT(synth_channels, i).type == type) {
                synth_channel_fade(&ARRAY_AT(synth_channels, i), volume, time, ticks);
                ARRAY_AT(synth_channels, i).seqId = 0xFFFFFFFFu;
            }
        }
        return;
    default:
        i = vGroup;
        synth_channel_fade(&ARRAY_AT(synth_channels, i), volume, time, ticks);
        ARRAY_AT(synth_channels, i).seqMode = seqMode;
        ARRAY_AT(synth_channels, i).seqId = seqId;
        return;
    }
}

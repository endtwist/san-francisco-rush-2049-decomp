/*
 * inpResetMidiCtrl — MusyX input layer: resets a channel's controllers.
 *
 * Zeroes the channel's 134 controller bytes (in set `set`, or the per-voice
 * FX table for set 255), then sets the defaults: volume (7) 127, pan (10)
 * 64, pitch wheel (128) 64, doppler (132) 64 and the rest of the used
 * controllers 0. The last note is set to 255 and the portamento flag
 * cleared.
 *
 * ROM: 0x80020820 (484 bytes)
 */
#include "native/types.h"
#include "musyx_native.h"
#include "musyx.h"
#include "native/array_bounds.h"


/* the 134 controller bytes of a channel: set s channel c is channel s * 16 + c of the table, the default set (255) follows the 8 sets; a controller
 * past the 134 bytes names the next channel's, a set past the table what follows it (ARRAY_AT) */
static MidiChannelControls *mx_midi_ctrl(u8 channel, u8 set)
{
    s32 index = set != 255 ? set * 16 + channel : 128 + channel;
    return &ARRAY_AT(midi_ctrl_channels, index);
}

void inpResetMidiCtrl(u8 channel, u8 set)
{
    MidiChannelControls *row = mx_midi_ctrl(channel, set);
    u32 i;
    for (i = 0; i < 134; i++) {
        row->ctrl[i] = 0;
    }
    inpSetMidiCtrl(7, channel, set, 127);
    inpSetMidiCtrl(10, channel, set, 64);
    inpSetMidiCtrl(128, channel, set, 64);
    inpSetMidiCtrl(129, channel, set, 0);
    inpSetMidiCtrl(64, channel, set, 0);
    inpSetMidiCtrl(65, channel, set, 0);
    inpSetMidiCtrl(91, channel, set, 0);
    inpSetMidiCtrl(131, channel, set, 0);
    inpSetMidiCtrl(132, channel, set, 64);
    inpSetMidiCtrl(133, channel, set, 0);
    inpSetMidiLastNote(channel, set, 255);
    synth_porta_flag_set(channel, set, 0);
}

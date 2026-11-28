/*
 * inpSetMidiCtrl — MusyX input layer: stores a 7-bit controller value (value
 * & 127) for (controller, channel, set); set 255 selects the per-voice FX
 * rows (128 + channel) of midi_ctrl_channels, anything else row set * 16 + channel.
 *
 * ROM: 0x80020610 (156 bytes)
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

void inpSetMidiCtrl(u8 controller, u8 channel, u8 set, u8 value)
{
    ARRAY_AT(mx_midi_ctrl(channel, set)->ctrl, controller) = (u8)(value & 0x7F);
}

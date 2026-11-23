/*
 * inpSetMidiCtrl — MusyX input layer: stores a 7-bit controller value (value
 * & 127) for (controller, channel, set); set 255 selects the per-voice FX
 * rows (128 + channel) of midi_ctrl_channels, anything else row set * 16 + channel.
 *
 * ROM: 0x80020610 (156 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "musyx_native.h"

void pp_inpSetMidiCtrl(u8 controller, u8 channel, u8 set, u8 value);

/* the 134 controller bytes of a channel: set s channel c is channel s * 16 + c of the table, the default set (255) follows the 8 sets */
static u8 *mx_midi_ctrl(u8 channel, u8 set)
{
    s32 index = set != 255 ? set * 16 + channel : 128 + channel;
    MX_CHECK(index, midi_ctrl_channels);
    return midi_ctrl_channels[index].ctrl;
}

void pp_inpSetMidiCtrl(u8 controller, u8 channel, u8 set, u8 value)
{
    MX_CHECK(controller, midi_ctrl_channels[0].ctrl);
    mx_midi_ctrl(channel, set)[controller] = (u8)(value & 127);
}

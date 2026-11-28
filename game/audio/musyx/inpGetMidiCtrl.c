/*
 * inpGetMidiCtrl — MusyX input layer: reads a controller as a 14-bit value.
 *
 * Controllers live in one row per channel (midi_ctrl_channels): channel c of set `set`
 * is row set * 16 + c, and for set 255 row 128 + c (the per-voice FX rows).
 * Controllers below 64 and the pairs 128/129 and 132/133 combine an MSB and
 * LSB byte (MSB << 7 | LSB); 64 to 69 are switches reading 0 or 0x3FFF; 96
 * to 101 always read 0; the rest are the 7-bit value shifted left by 7.
 *
 * ROM: 0x80020A04 (932 bytes)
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

u16 inpGetMidiCtrl(u8 controller, u8 channel, u8 set)
{
    const MidiChannelControls *row = mx_midi_ctrl(channel, set);
    u32 pair;
    if (controller < 64) {
        pair = controller & 31;
        return (u16)((row->ctrl[pair] << 7) | row->ctrl[pair + 32]);
    } else if (controller == 128 || controller == 129 || controller == 132 || controller == 133) {
        pair = controller & 0xFE;
        return (u16)((row->ctrl[pair] << 7) | row->ctrl[pair + 1]);
    } else if (controller < 70) {
        return (u16)(ARRAY_AT(row->ctrl, controller) < 64 ? 0 : 16383);
    } else if (controller >= 96 && controller <= 101) {
        return 0;
    }
    return (u16)(ARRAY_AT(row->ctrl, controller) << 7);
}

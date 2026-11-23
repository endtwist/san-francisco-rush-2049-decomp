/*
 * inpSetMidiLastNote — MusyX input layer: stores the last note for (channel,
 * set) in midi_last_note[set * 16 + channel], or in midi_last_note[128 + channel]
 * when set is 255.
 *
 * ROM: 0x80020F4C (76 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "musyx_native.h"

void pp_inpSetMidiLastNote(u8 channel, u8 set, u8 value);

/* the last note of a channel: set s channel c is byte s * 16 + c of the table, the default set (255) follows the 8 sets */
static u8 *mx_midi_last_note(u8 channel, u8 set)
{
    s32 index = set != 255 ? set * 16 + channel : 128 + channel;
    MX_CHECK(index, midi_last_note);
    return &midi_last_note[index];
}

void pp_inpSetMidiLastNote(u8 channel, u8 set, u8 value)
{
    *mx_midi_last_note(channel, set) = value;
}

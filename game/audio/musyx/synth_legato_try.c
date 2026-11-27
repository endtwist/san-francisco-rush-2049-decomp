/*
 * synth_legato_try — MusyX synth: if the MIDI channel is in legato
 * (portamento) mode, re-keys its voices with synth_legato_retrigger() and
 * returns the voice id; otherwise, or if none was found, returns 0xFFFFFFFF.
 *
 * ROM: 0x80019ED0 (120 bytes)
 */
#include "native/types.h"
#include "musyx.h"


u32 synth_legato_try(u8 key, u8 channel, u8 set)
{
    u32 identifier;
    if (channel != 255 && (u8)synth_porta_flag_get(channel, set) != 0) {
        key = (u8)(key & 0x7F);
        identifier = synth_legato_retrigger(key, channel, set);
        if (identifier != 0xFFFFFFFFu) {
            return identifier;
        }
    }
    return 0xFFFFFFFFu;
}

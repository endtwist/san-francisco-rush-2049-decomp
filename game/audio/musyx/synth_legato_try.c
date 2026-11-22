/*
 * synth_legato_try — MusyX synth: if the MIDI channel is in legato
 * (portamento) mode, re-keys its voices with synth_legato_retrigger() and
 * returns the voice id; otherwise, or if none was found, returns 0xFFFFFFFF.
 *
 * ROM: 0x80019ED0 (120 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "rom_calls.h"
u32 pp_synth_legato_retrigger(u8 key, u8 channel, u8 set);
u8 pp_synth_porta_flag_get(u8 channel, u8 set);

u32 pp_synth_legato_try(u8 key, u8 channel, u8 set);

u32 pp_synth_legato_try(u8 key, u8 channel, u8 set)
{
    u32 identifier;
    if (channel != 255 && (u8)pp_synth_porta_flag_get(channel, set) != 0) {
        key = (u8)(key & 127);
        identifier = pp_synth_legato_retrigger(key, channel, set);
        if (identifier != 4294967295u) {
            return identifier;
        }
    }
    return 4294967295u;
}

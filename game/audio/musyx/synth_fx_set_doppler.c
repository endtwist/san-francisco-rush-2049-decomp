/*
 * synth_fx_set_doppler — MusyX: sets the doppler value of a sound.
 *
 * Walks the voice chain of the public id and writes `value` as the 14-bit
 * controller pair 132/133 on each voice's controller row. Returns 0 if any
 * voice was found, otherwise -1.
 *
 * ROM: 0x8001B4A4 (336 bytes)
 */
#include "native/types.h"
#include "native/nat_bounds.h"
#include "musyx.h"


s32 pp_synth_fx_set_doppler(u32 identifier, u16 value)
{
    VoiceState *voice;
    s32 result = -1;
    u8 slot;
    identifier = pp_vidGetInternalId(identifier);
    while (identifier != 0xFFFFFFFFu) {
        voice = &NAT_AT(synth_voice_table, identifier & 0xFF);
        if (voice->identifier != identifier) {
            return result;
        }
        result = 0;
        slot = (u8)(identifier & 0xFF);
        if (voice->flags & 2) {
            pp_inpSetMidiCtrl(132, slot, voice->channel55, (u8)(value >> 7));
            pp_inpSetMidiCtrl(133, slot, voice->channel55, (u8)(value & 0x7F));
        } else {
            pp_inpSetMidiCtrl(132, slot, voice->set, (u8)(value >> 7));
            pp_inpSetMidiCtrl(133, slot, voice->set, (u8)(value & 0x7F));
        }
        identifier = voice->next_identifier;
    }
    return result;
}

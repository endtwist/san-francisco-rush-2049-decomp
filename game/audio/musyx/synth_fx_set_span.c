/*
 * synth_fx_set_span — MusyX: sets controller 131 (surround pan) to `value`
 * on every voice of a public sound id's chain. Returns 0 if any voice was
 * found, otherwise -1.
 *
 * ROM: 0x8001B3A0 (260 bytes)
 */
#include "native/types.h"
#include "native/nat_bounds.h"
#include "musyx.h"


s32 pp_synth_fx_set_span(u32 identifier, u8 value)
{
    VoiceState *voice;
    s32 result = -1;
    identifier = (u32)pp_vidGetInternalId(identifier);
    while (identifier != 0xFFFFFFFFu) {
        voice = &NAT_AT(synth_voice_table, identifier & 0xFF);
        if (voice->identifier != identifier) {
            return result;
        }
        result = 0;
        if (voice->flags & 2) {
            pp_inpSetMidiCtrl(131, (u8)(identifier & 0xFF), voice->channel55, value);
        } else {
            pp_inpSetMidiCtrl(131, (u8)(identifier & 0xFF), voice->set, value);
        }
        identifier = voice->next_identifier;
    }
    return result;
}

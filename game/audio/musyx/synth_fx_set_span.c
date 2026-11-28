/*
 * synth_fx_set_span — MusyX: sets controller 131 (surround pan) to `value`
 * on every voice of a public sound id's chain. Returns 0 if any voice was
 * found, otherwise -1.
 *
 * ROM: 0x8001B3A0 (260 bytes)
 */
#include "native/types.h"
#include "native/array_bounds.h"
#include "musyx.h"


s32 synth_fx_set_span(u32 identifier, u8 value)
{
    VoiceState *voice;
    s32 result = -1;
    identifier = (u32)vidGetInternalId(identifier);
    while (identifier != 0xFFFFFFFFu) {
        voice = &ARRAY_AT(synth_voice_table, identifier & 0xFF);
        if (voice->identifier != identifier) {
            return result;
        }
        result = 0;
        if (voice->flags & 2) {
            inpSetMidiCtrl(131, (u8)(identifier & 0xFF), voice->midi_set, value);
        } else {
            inpSetMidiCtrl(131, (u8)(identifier & 0xFF), voice->set, value);
        }
        identifier = voice->next_identifier;
    }
    return result;
}

/*
 * synth_legato_retrigger — MusyX synth: re-keys running voices instead of
 * starting new ones.
 *
 * For every voice on the same MIDI channel and set that is still held
 * (key-off not received, or keyed off but the 0x40000000 flag set) and
 * active in hardware, the glide start pitch is set from its current key, its
 * note changes to the new `key` relative to its base key, detune and glide
 * are cleared, and it is relinked into a new voice id chain. Returns the id
 * of the chain, or 0xFFFFFFFF if no voice was found. The last-started voice
 * is updated and the channel's last note stored.
 *
 * ROM: 0x80019C8C (580 bytes)
 */
#include "native/types.h"
#include "musyx_native.h"
#include "musyx.h"


u32 pp_synth_legato_retrigger(u8 key, u8 channel, u8 set)
{
    u32 i;
    u32 result;
    u32 previous = 0;
    VoiceState *state;
    VoiceState *last = NULL;
    result = 0xFFFFFFFFu;
    MX_CHECK_COUNT(snd_voice_config.voice_count, synth_voice_table);
    for (i = 0; i < snd_voice_config.voice_count; i++) {
        state = &synth_voice_table[i];
        if (state->identifier != 0xFFFFFFFFu && state->channel == channel && state->set == set && (state->flags & 16) && (!(state->flags & 8) || (state->flags & 0x40000000)) && (u8)pp_hwIsActive(i)) {
            last = state;
            state->pitch = ((u32)state->key << 16) + (u32)pp_div_s32(state->cents * 65536, 100);
            state->original_key = (u8)state->key;
            state->key = (u16)(key + (state->key & 0xFF) - (u8)state->base_key);
            state->base_key = key;
            state->cents = 0;
            state->glide = 0;
            state->flags = state->flags | 0x80800;
            pp_vidRemoveVoiceReferences(state);
            if (result == 0xFFFFFFFFu) {
                state->next_identifier = 0xFFFFFFFFu;
                state->parent_identifier = 0xFFFFFFFFu;
                result = pp_vidMakeNew(state);
                previous = state->identifier;
            } else {
                MX_CHECK(previous & 0xFF, synth_voice_table);
                synth_voice_table[previous & 0xFF].next_identifier = state->identifier;
                state->parent_identifier = previous;
                previous = state->identifier;
            }
        }
    }
    if (result != 0xFFFFFFFFu) {
        pp_voiceSetLastStarted(last);
        pp_inpSetMidiLastNote(last->channel, last->set, (u8)last->key);
    }
    return result;
}

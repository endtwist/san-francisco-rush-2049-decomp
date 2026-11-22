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
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "rom_calls.h"
#include "musyx_native.h"
void pp_vidRemoveVoiceReferences(VoiceState *state);
u32 pp_vidMakeNew(VoiceState *state);
void pp_voiceSetLastStarted(VoiceState *voice);
u8 pp_hwIsActive(s32 index);
void pp_inpSetMidiLastNote(u8 channel, u8 set, u8 value);

u32 pp_synth_legato_retrigger(u8 key, u8 channel, u8 set);

u32 pp_synth_legato_retrigger(u8 key, u8 channel, u8 set)
{
    u32 i;
    u32 result;
    u32 previous = 0;
    VoiceState *state;
    VoiceState *last = NULL;
    result = 4294967295u;
    MX_CHECK_COUNT(snd_engine_8004FA18.voice_count, synth_voice_table);
    for (i = 0; i < snd_engine_8004FA18.voice_count; i++) {
        state = &synth_voice_table[i];
        if (state->identifier != 4294967295u && state->channel == channel && state->set == set && (state->flags & 16) && (!(state->flags & 8) || (state->flags & 1073741824)) && (u8)pp_hwIsActive(i)) {
            last = state;
            state->pitch = ((u32)state->key << 16) + (u32)pp_div_s32(state->cents * 65536, 100);
            state->original_key = (u8)state->key;
            state->key = (u16)(key + (state->key & 255) - (u8)state->base_key);
            state->base_key = key;
            state->cents = 0;
            state->glide = 0;
            state->flags = state->flags | 526336;
            pp_vidRemoveVoiceReferences(state);
            if (result == 4294967295u) {
                state->next_identifier = 4294967295u;
                state->parent_identifier = 4294967295u;
                result = pp_vidMakeNew(state);
                previous = state->identifier;
            } else {
                MX_CHECK(previous & 255, synth_voice_table);
                synth_voice_table[previous & 255].next_identifier = state->identifier;
                state->parent_identifier = previous;
                previous = state->identifier;
            }
        }
    }
    if (result != 4294967295u) {
        pp_voiceSetLastStarted(last);
        pp_inpSetMidiLastNote(last->channel, last->set, (u8)last->key);
    }
    return result;
}

PPRet pp_thunk_synth_legato_retrigger(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_synth_legato_retrigger((u8)a[0].v.i, (u8)a[1].v.i, (u8)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_synth_legato_retrigger = { "synth_legato_retrigger", 0x80019C8Cu, "iii", 'i', 32, pp_thunk_synth_legato_retrigger, 'g' };

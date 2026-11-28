/*
 * voiceKillSound — MusyX synth: kills every voice of a public sound id.
 *
 * When the engine is running, walks the sound's voice chain, kills each
 * voice that still has a macro and keys off its hardware voice. Returns 0 if
 * any voice was found, otherwise -1.
 *
 * ROM: 0x8001FA18 (204 bytes)
 */
#include "native/types.h"
#include "musyx_native.h"
#include "musyx_voice.h"
#include "musyx.h"
#include "native/array_bounds.h"


/* Kills every voice of the public sound id `key` (the chain starts at the voice the id node names) and keys off its hardware
 * voice. Returns 0 if any voice was found, else -1. */
s32 voiceKillSound(u32 key)
{
    s32 result;
    u32 index;
    u32 next;
    result = -1;
    if (snd_engine.initialized) {
        key = (u32)vidGetInternalId(key);
        while (key != 0xFFFFFFFFu) {
            index = key & 0xFF;
            next = ARRAY_AT(synth_voice_table, index).next_identifier;
            if (key == ARRAY_AT(synth_voice_table, index).identifier) {
                result = 0;
                if (ARRAY_AT(synth_voice_table, index).macro_start != NULL)
                    voiceKill(&ARRAY_AT(synth_voice_table, index));
                hwKeyOff((s32)index);
            }
            key = next;
        }
    }
    return result;
}

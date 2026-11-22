/*
 * synthSendKeyOff — MusyX: sends a key-off to a sound.
 *
 * When the engine is running, looks up the voice chain of the public id
 * `key` and sets the key-off flag (bit 8 of offset 0x24) on each of its
 * voices. Returns 0 if any voice was found, otherwise -1.
 *
 * ROM: 0x8001B8C4 (164 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "rom_calls.h"
#include "musyx_native.h"
s32 pp_vidGetInternalId(u32 key);

s32 pp_synthSendKeyOff(u32 key);

s32 pp_synthSendKeyOff(u32 key)
{
    VoiceState *voice;
    s32 result = -1;
    if (snd_engine.initialized) {
        key = (u32)pp_vidGetInternalId(key);
        while (key != 4294967295u) {
            voice = &NAT_AT(synth_voice_table, key & 255);
            if (voice->identifier == key) {
                voice->flags = voice->flags | 8;
                result = 0;
            }
            key = voice->next_identifier;
        }
    }
    return result;
}

PPRet pp_thunk_synthSendKeyOff(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_synthSendKeyOff(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_synthSendKeyOff = { "synthSendKeyOff", 0x8001B8C4u, "i", 'i', 32, pp_thunk_synthSendKeyOff, 'g' };

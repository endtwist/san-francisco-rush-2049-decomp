/*
 * voiceKillSound — MusyX synth: kills every voice of a public sound id.
 *
 * When the engine is running, walks the sound's voice chain, kills each
 * voice that still has a macro and keys off its hardware voice. Returns 0 if
 * any voice was found, otherwise -1.
 *
 * Also holds local copies of the helper functions listed below.
 *
 * ROM: 0x8001EAA0 (76 bytes)  vid_list_find
 * ROM: 0x8001EB10 (464 bytes)  vidRemoveVoiceReferences
 * ROM: 0x8001EDF4 (64 bytes)  vidGetInternalId
 * ROM: 0x8001F9D0 (72 bytes)  voiceKill
 * ROM: 0x8001FA18 (204 bytes)  voiceKillSound
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "musyx_native.h"
#include "rom_calls.h"
#include "musyx_voice.h"
void pp_voiceFree(VoiceState *state);
void pp_hwKeyOff(s32 index);

static VidNode *pp_vid_list_find(u32 key);
static s32 pp_vidGetInternalId(u32 key);
static void pp_voiceKill(VoiceState *state);
s32 pp_voiceKillSound(u32 key);

static VidNode *pp_vid_list_find(u32 key)
{
    VidNode *node;
    node = vid_list.head;
    while (node != NULL) {
        if (key == node->key)
            return node;
        if (key < node->key)
            break;
        node = node->next;
    }
    return NULL;
}

static s32 pp_vidGetInternalId(u32 key)
{
    VidNode *node;
    if (key != 4294967295u) {
        node = pp_vid_list_find(key);
        if (node != NULL)
            return node->value;
    }
    return -1;
}

static void pp_voiceKill(VoiceState *state)
{
    mx_vid_remove_voice_references(state);
    state->flags &= ~3u;
    state->age28 = 0;
    pp_voiceFree(state);
}

/* Kills every voice of the public sound id `key` (the chain starts at the voice the id node names) and keys off its hardware
 * voice. Returns 0 if any voice was found, else -1. */
s32 pp_voiceKillSound(u32 key)
{
    s32 result;
    u32 index;
    u32 next;
    result = -1;
    if (snd_engine.initialized) {
        key = (u32)pp_vidGetInternalId(key);
        while (key != 4294967295u) {
            index = key & 255;
            MX_CHECK(index, synth_voice_table);
            next = synth_voice_table[index].next_identifier;
            if (key == synth_voice_table[index].identifier) {
                result = 0;
                if (synth_voice_table[index].command00 != 0)
                    pp_voiceKill(&synth_voice_table[index]);
                pp_hwKeyOff((s32)index);
            }
            key = next;
        }
    }
    return result;
}

PPRet pp_thunk_voiceKillSound(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_voiceKillSound(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_voiceKillSound = { "voiceKillSound", 0x8001FA18u, "i", 'i', 32, pp_thunk_voiceKillSound, 'g' };

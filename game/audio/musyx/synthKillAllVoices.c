/*
 * synthKillAllVoices — MusyX: kills every voice.
 *
 * For each voice with a macro running it is killed (references removed,
 * flags cleared, voice freed); with `preserve_external` set, external voices
 * (sound effects) are skipped. Each hardware voice is then keyed off.
 *
 * Also holds local copies of the helper functions listed below.
 *
 * ROM: 0x8001EB10 (464 bytes)  vidRemoveVoiceReferences
 * ROM: 0x8001F9D0 (72 bytes)  voiceKill
 * ROM: 0x8001FAE4 (204 bytes)  synthKillAllVoices
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "rom_calls.h"
#include "musyx_native.h"
void pp_hwKeyOff(s32 index);
void pp_voiceFree(VoiceState *state);
void pp_voiceResetLastStarted(VoiceState *voice);

void pp_synthKillAllVoices(u8 preserve_external);

static void pp_vidRemoveVoiceReferences(VoiceState *state)
{
    pp_voiceResetLastStarted(state);
    if (state->identifier != 4294967295u) {
        if (state->parent_identifier != 4294967295u) {
            NAT_AT(synth_voice_table, state->parent_identifier & 255).next_identifier = state->next_identifier;
            if (state->next_identifier != 4294967295u) {
                NAT_AT(synth_voice_table, state->next_identifier & 255).parent_identifier = state->parent_identifier;
            }
        } else if (state->next_identifier != 4294967295u) {
            state->entry18->value = (s32)state->next_identifier;
            NAT_AT(synth_voice_table, state->next_identifier & 255).parent_identifier = 4294967295u;
            synth_voice_table[state->next_identifier & 255].entry18 = state->entry18;
        } else {
            VidNode *node = state->entry18;
            if (node->previous != NULL) {
                node->previous->next = node->next;
            } else {
                vid_list.head = node->next;
            }
            if (node->next != NULL) {
                node->next->previous = node->previous;
            }
            node->next = vid_list.free_nodes;
            if (vid_list.free_nodes != NULL) {
                vid_list.free_nodes->previous = node;
            }
            node->previous = NULL;
            vid_list.free_nodes = node;
        }
    }
}

static void pp_voiceKill(VoiceState *state)
{
    pp_vidRemoveVoiceReferences(state);
    state->flags = state->flags & ~3u;
    state->age28 = 0;
    pp_voiceFree(state);
}

void pp_synthKillAllVoices(u8 preserve_external)
{
    s32 i;
    for (i = 0; i < snd_engine_8004FA18.voice_count; i++) {
        VoiceState *voice = &NAT_AT(synth_voice_table, i);
        if (voice->command00 != 0) {
            if (!preserve_external || (preserve_external && !voice->external4C)) {
                pp_voiceKill(voice);
                voice->command00 = 0;
                voice->flags = voice->flags & ~3u;
            } else {
                continue;
            }
        }
        pp_hwKeyOff(i);
    }
}

PPRet pp_thunk_synthKillAllVoices(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_synthKillAllVoices((u8)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_synthKillAllVoices = { "synthKillAllVoices", 0x8001FAE4u, "i", 'v', 32, pp_thunk_synthKillAllVoices, 'g' };

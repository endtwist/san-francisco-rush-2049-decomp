/*
 * synthKillAllVoices — MusyX: kills every voice.
 *
 * For each voice with a macro running it is killed (references removed,
 * flags cleared, voice freed); with `preserve_external` set, external voices
 * (sound effects) are skipped. Each hardware voice is then keyed off.
 *
 * ROM: 0x8001FAE4 (204 bytes)
 */
#include "native/types.h"
#include "native/nat_bounds.h"
#include "musyx.h"
void pp_voiceResetLastStarted(VoiceState *voice);


void pp_synthKillAllVoices(u8 preserve_external)
{
    s32 i;
    for (i = 0; i < snd_voice_config.voice_count; i++) {
        VoiceState *voice = &NAT_AT(synth_voice_table, i);
        if (voice->macro_start != NULL) {
            if (!preserve_external || (preserve_external && !voice->external)) {
                pp_voiceKill(voice);
                voice->macro_start = NULL;
                voice->flags = voice->flags & ~3u;
            } else {
                continue;
            }
        }
        pp_hwKeyOff(i);
    }
}

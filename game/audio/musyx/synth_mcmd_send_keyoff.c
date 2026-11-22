/*
 * synth_mcmd_send_keyoff — SoundMacro command 0x09 (SENDKEYOFF): keys off
 * other voices.
 *
 * For every voice whose identifier equals the command's macro id combined
 * with the key (the command's offset plus this voice's base key), calls
 * pp_macSetExternalKeyoff().
 *
 * ROM: 0x80022324 (172 bytes)
 */
#include "pp_rt.h"
#include "rom_calls.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_idx.h"
s32 pp_macSetExternalKeyoff(u32 id);

u8 pp_synth_mcmd_send_keyoff(VoiceState *voice, MacroCommand *command);

u8 pp_synth_mcmd_send_keyoff(VoiceState *voice, MacroCommand *command)
{
    u32 i;
    u32 id;
    id = (((command->word0 >> 8) & 255) + voice->base_key) << 8;
    id = id | ((command->word0 >> 16) << 16);
    for (i = 0; i < snd_engine_8004FA18.voice_count; ++i) {
        if ((id | i) == synth_voice_table[NAT_IDX(i, 32)].identifier)
            pp_macSetExternalKeyoff(id | i);
    }
    return 0;
}

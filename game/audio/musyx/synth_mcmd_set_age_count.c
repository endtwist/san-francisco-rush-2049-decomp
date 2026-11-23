/*
 * synth_mcmd_set_age_count — SoundMacro command 0x31 (SET_AGECOUNT): sets
 * the voice's age counter (offset 0x28) to the command's u16 value shifted
 * left by 15.
 *
 * ROM: 0x8002243C (32 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"

u8 pp_synth_mcmd_set_age_count(VoiceState *state, MacroCommand *command);

u8 pp_synth_mcmd_set_age_count(VoiceState *state, MacroCommand *command)
{
    state->age28 = (u32)((u16)(command->word0 >> 16) << 15);
    return 0;
}

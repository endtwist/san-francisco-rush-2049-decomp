/*
 * synth_mcmd_send_flag — SoundMacro command 0x32 (SEND_FLAG): stores a value
 * in the global flag table (synth_global_variables, one u16 per flag id).
 *
 * ROM: 0x800225AC (48 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_idx.h"

u8 pp_synth_mcmd_send_flag(VoiceState *state, MacroCommand *command);

u8 pp_synth_mcmd_send_flag(VoiceState *state, MacroCommand *command)
{
    synth_global_variables[NAT_IDX((u8)(command->word0 >> 8), 16)] = (s16)(u8)(command->word0 >> 16);
    return 0;
}

/*
 * synth_mcmd_set_var — SoundMacro command 0x65 (SET_VAR): sets a SoundMacro
 * variable to a signed 16-bit immediate with synth_var_set().
 *
 * ROM: 0x80023D70 (72 bytes)
 */
#include "pp_rt.h"
#include "rom_calls.h"
#include "native/types.h"
#include "native/nat.h"
void pp_synth_var_set(VoiceState *voice, u8 isController, u8 index, s16 value);

u8 pp_synth_mcmd_set_var(VoiceState *state, MacroCommand *command);

u8 pp_synth_mcmd_set_var(VoiceState *state, MacroCommand *command)
{
    {
        pp_synth_var_set(state, (u8)(command->word0 >> 8), (u8)(command->word0 >> 16), (s16)command->word1);
        return 0;
    }
}

PPRet pp_thunk_synth_mcmd_set_var(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_synth_mcmd_set_var((VoiceState *)nat_ptr(a[0].v.i), (MacroCommand *)nat_obj_at(NAT_SID_MacroCommand, a[1].v.i));
    return r;
}
const PPPortInfo pp_info_synth_mcmd_set_var = { "synth_mcmd_set_var", 0x80023D70u, "ii", 'i', 8, pp_thunk_synth_mcmd_set_var, 'g' };

/*
 * synth_mcmd_set_var — SoundMacro command 0x65 (SET_VAR): sets a SoundMacro
 * variable to a signed 16-bit immediate with synth_var_set().
 *
 * ROM: 0x80023D70 (72 bytes)
 */
#include "pp_rt.h"

u8 pp_synth_mcmd_set_var(u32 state, u32 command);

u8 pp_synth_mcmd_set_var(u32 state, u32 command)
{
    {
        pp_call_v(0x80023B50u, "iiii", "synth_var_set", 4, pp_ai(state), pp_ai((u8)(pp_ld_u32(command + 0 /*MacroCommand.word*/ + 0 * 4u) >> 8)), pp_ai((u8)(pp_ld_u32(command + 0 /*MacroCommand.word*/ + 0 * 4u) >> 16)), pp_ai((u32)(s16)pp_ld_u32(command + 0 /*MacroCommand.word*/ + 1 * 4u)));
        return 0;
    }
}

PPRet pp_thunk_synth_mcmd_set_var(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_synth_mcmd_set_var(a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_synth_mcmd_set_var = { "synth_mcmd_set_var", 0x80023D70u, "ii", 'i', 8, pp_thunk_synth_mcmd_set_var, 'g' };

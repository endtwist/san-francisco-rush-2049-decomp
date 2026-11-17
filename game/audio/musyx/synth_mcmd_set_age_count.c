/*
 * synth_mcmd_set_age_count — SoundMacro command 0x31 (SET_AGECOUNT): sets
 * the voice's age counter (offset 0x28) to the command's u16 value shifted
 * left by 15.
 *
 * ROM: 0x8002243C (32 bytes)
 */
#include "pp_rt.h"

u8 pp_synth_mcmd_set_age_count(u32 state, u32 command);

u8 pp_synth_mcmd_set_age_count(u32 state, u32 command)
{
    {
        pp_st_u32(state + 40 /*MacroState_8002243C.field28*/, (u32)((u16)(pp_ld_u32(command + 0 /*MacroCommand_8002243C.word*/ + 0 * 4u) >> 16) << 15));
        return 0;
    }
}

PPRet pp_thunk_synth_mcmd_set_age_count(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_synth_mcmd_set_age_count(a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_synth_mcmd_set_age_count = { "synth_mcmd_set_age_count", 0x8002243Cu, "ii", 'i', 8, pp_thunk_synth_mcmd_set_age_count, 'g' };

/*
 * synth_mcmd_key_off — SoundMacro command 0x12 (KEYOFF): sets the voice's
 * release flag (0x80).
 *
 * ROM: 0x80022A78 (32 bytes)
 */
#include "pp_rt.h"

u8 pp_synth_mcmd_key_off(u32 state, u32 command);

u8 pp_synth_mcmd_key_off(u32 state, u32 command)
{
    {
        pp_st_u32(state + 36 /*MacroState_80022A78.flags24*/, pp_ld_u32(state + 36 /*MacroState_80022A78.flags24*/) | 128);
        return 0;
    }
}

PPRet pp_thunk_synth_mcmd_key_off(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_synth_mcmd_key_off(a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_synth_mcmd_key_off = { "synth_mcmd_key_off", 0x80022A78u, "ii", 'i', 8, pp_thunk_synth_mcmd_key_off, 'g' };

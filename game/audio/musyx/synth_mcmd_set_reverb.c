/*
 * synth_mcmd_set_reverb — SoundMacro command 0x34: stores the voice's reverb
 * scale (offset 0x99) and offset (offset 0x9A) from the command.
 *
 * ROM: 0x80023734 (32 bytes)
 */
#include "pp_rt.h"

u8 pp_synth_mcmd_set_reverb(u32 state, u32 command);

u8 pp_synth_mcmd_set_reverb(u32 state, u32 command)
{
    {
        pp_st_u8(state + 153 /*MacroState_80023734.field99*/, (u8)(pp_ld_u32(command + 0 /*MacroCommand_80023734.word*/ + 0 * 4u) >> 8));
        pp_st_u8(state + 154 /*MacroState_80023734.field9A*/, (u8)(pp_ld_u32(command + 0 /*MacroCommand_80023734.word*/ + 0 * 4u) >> 16));
        return 0;
    }
}

PPRet pp_thunk_synth_mcmd_set_reverb(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_synth_mcmd_set_reverb(a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_synth_mcmd_set_reverb = { "synth_mcmd_set_reverb", 0x80023734u, "ii", 'i', 8, pp_thunk_synth_mcmd_set_reverb, 'g' };

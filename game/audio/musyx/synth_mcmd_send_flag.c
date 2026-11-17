/*
 * synth_mcmd_send_flag — SoundMacro command 0x32 (SEND_FLAG): stores a value
 * in the global flag table at 0x8004BE98 (u16 per flag id).
 *
 * ROM: 0x800225AC (48 bytes)
 */
#include "pp_rt.h"

u8 pp_synth_mcmd_send_flag(u32 state, u32 command);

u8 pp_synth_mcmd_send_flag(u32 state, u32 command)
{
    {
        pp_st_u16(0x8004BE98u + (u8)(pp_ld_u32(command + 0 /*MacroCommand_800225AC.word*/ + 0 * 4u) >> 8) * 2u, (u8)(pp_ld_u32(command + 0 /*MacroCommand_800225AC.word*/ + 0 * 4u) >> 16));
        return 0;
    }
}

PPRet pp_thunk_synth_mcmd_send_flag(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_synth_mcmd_send_flag(a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_synth_mcmd_send_flag = { "synth_mcmd_send_flag", 0x800225ACu, "ii", 'i', 8, pp_thunk_synth_mcmd_send_flag, 'g' };

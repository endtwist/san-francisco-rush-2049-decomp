/*
 * synth_mcmd_split_vel — SoundMacro command 0x03 (SPLITVEL): if the voice's
 * velocity (top bits of its volume, offset 0x30) is at least the given
 * value, continues at a step of another macro.
 *
 * ROM: 0x80021CDC (128 bytes)
 */
#include "pp_rt.h"

u8 pp_synth_mcmd_split_vel(u32 state, u32 command);

u8 pp_synth_mcmd_split_vel(u32 state, u32 command)
{
    {
        u32 address;
        if ((pp_ld_u32(state + 48 /*MacroState.field30*/) >> 16) >= (u8)(pp_ld_u32(command + 0 /*MacroCommand.word*/ + 0 * 4u) >> 8))
            {
                if ((address = pp_call_i(0x80016C20u, "i", "dataGetMacro", 1, pp_ai((u16)(pp_ld_u32(command + 0 /*MacroCommand.word*/ + 0 * 4u) >> 16)))) != 0)
                    {
                        pp_st_u32(state + 0 /*MacroState.field00*/, address);
                        pp_st_u32(state + 4 /*MacroState.field04*/, address + (pp_ld_u32(command + 0 /*MacroCommand.word*/ + 1 * 4u) & 65535) * 8u);
                    }
            }
        return 0;
    }
}

PPRet pp_thunk_synth_mcmd_split_vel(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_synth_mcmd_split_vel(a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_synth_mcmd_split_vel = { "synth_mcmd_split_vel", 0x80021CDCu, "ii", 'i', 8, pp_thunk_synth_mcmd_split_vel, 'g' };

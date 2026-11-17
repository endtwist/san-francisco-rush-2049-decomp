/*
 * synth_mcmd_pitch_wheel_range — SoundMacro command 0x33 (PITCHWHEEL_R):
 * stores the pitch wheel range bytes of the voice (offsets 0x6A and 0x6B)
 * from the command.
 *
 * ROM: 0x800225DC (32 bytes)
 */
#include "pp_rt.h"

u8 pp_synth_mcmd_pitch_wheel_range(u32 state, u32 command);

u8 pp_synth_mcmd_pitch_wheel_range(u32 state, u32 command)
{
    {
        pp_st_u8(state + 106 /*MacroState_800225DC.field6A*/, (u8)(pp_ld_u32(command + 0 /*MacroCommand_800225DC.word*/ + 0 * 4u) >> 16));
        pp_st_u8(state + 107 /*MacroState_800225DC.field6B*/, (u8)(pp_ld_u32(command + 0 /*MacroCommand_800225DC.word*/ + 0 * 4u) >> 8));
        return 0;
    }
}

PPRet pp_thunk_synth_mcmd_pitch_wheel_range(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_synth_mcmd_pitch_wheel_range(a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_synth_mcmd_pitch_wheel_range = { "synth_mcmd_pitch_wheel_range", 0x800225DCu, "ii", 'i', 8, pp_thunk_synth_mcmd_pitch_wheel_range, 'g' };

/*
 * synth_mcmd_pitch_sweep — SoundMacro commands 0x1D and 0x1E (PITCHSWEEP1
 * and 2, selected by `index`).
 *
 * Sets up sweep `index`: the step count, and a per-step pitch change (a
 * signed value converted with hwFrq2Pitch() and shifted left by 16). Then
 * waits like WAIT with a 0 argument.
 *
 * ROM: 0x8002300C (164 bytes)
 */
#include "pp_rt.h"

u8 pp_synth_mcmd_pitch_sweep(u32 state, u32 command, s32 index);

u8 pp_synth_mcmd_pitch_sweep(u32 state, u32 command, s32 index)
{
    {
        s32 delta;
        pp_st_u32(state + 64 /*MacroState.sweepOffset40*/ + (u32)index * 4u, 0);
        pp_st_u8(state + 72 /*MacroState.sweepNumber48*/ + (u32)index * 1u, (u8)(pp_ld_u32(command + 0 /*MacroCommand.word*/ + 0 * 4u) >> 8));
        pp_st_u8(state + 176 /*MacroState.sweepCountB0*/ + (u32)index * 1u, pp_ld_u8(state + 72 /*MacroState.sweepNumber48*/ + (u32)index * 1u));
        delta = (s16)(pp_ld_u32(command + 0 /*MacroCommand.word*/ + 0 * 4u) >> 16);
        if (delta >= 0)
            {
                delta = (s32)pp_call_i(0x80014D30u, "i", "hwFrq2Pitch", 1, pp_ai((u32)delta));
            }
        else
            {
                delta = (s32)(0u - pp_call_i(0x80014D30u, "i", "hwFrq2Pitch", 1, pp_ai((u32)-delta)));
            }
        pp_st_u32(state + 124 /*MacroState.sweepAddition7C*/ + (u32)index * 4u, (u32)delta << 16);
        pp_st_u32(command + 0 /*MacroCommand.word*/ + 0 * 4u, 0);
        return (u8)pp_call_i(0x8002193Cu, "ii", "synth_mcmd_wait", 2, pp_ai(state), pp_ai(command));
    }
}

PPRet pp_thunk_synth_mcmd_pitch_sweep(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_synth_mcmd_pitch_sweep(a[0].v.i, a[1].v.i, (s32)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_synth_mcmd_pitch_sweep = { "synth_mcmd_pitch_sweep", 0x8002300Cu, "iii", 'i', 8, pp_thunk_synth_mcmd_pitch_sweep, 'g' };

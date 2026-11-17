/*
 * synth_mcmd_add_age_count — SoundMacro command 0x30 (ADD_AGECOUNT): adds a
 * signed 16-bit value to the voice's age counter (offset 0x28, kept shifted
 * left by 15), clamping it to 0..65535.
 *
 * ROM: 0x800223D0 (108 bytes)
 */
#include "pp_rt.h"

u8 pp_synth_mcmd_add_age_count(u32 state, u32 command);

u8 pp_synth_mcmd_add_age_count(u32 state, u32 command)
{
    {
        s32 delta;
        u32 parameter;
        s32 value;
        parameter = pp_ld_u32(command + 0 /*MacroCommand.word*/ + 0 * 4u);
        delta = (s16)(parameter >> 16);
        value = (s32)((pp_ld_u32(state + 40 /*MacroState.field28*/) >> 15) + (u32)delta);
        if (value < 0)
            {
                pp_st_u32(state + 40 /*MacroState.field28*/, 0);
            }
        else
            if (value > 65535)
                {
                    pp_st_u32(state + 40 /*MacroState.field28*/, 2147450880);
                }
            else
                {
                    pp_st_u32(state + 40 /*MacroState.field28*/, (u32)value << 15);
                }
        return 0;
    }
}

PPRet pp_thunk_synth_mcmd_add_age_count(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_synth_mcmd_add_age_count(a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_synth_mcmd_add_age_count = { "synth_mcmd_add_age_count", 0x800223D0u, "ii", 'i', 8, pp_thunk_synth_mcmd_add_age_count, 'g' };

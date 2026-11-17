/*
 * synth_mcmd_age_cnt_speed — SoundMacro command 0x38 (AGECNT_SPEED): sets
 * how fast the age counter runs down (offset 0x2C) to the counter divided by
 * the given time, or 0 if the time is 0.
 *
 * ROM: 0x8002245C (84 bytes)
 */
#include "pp_rt.h"

u8 pp_synth_mcmd_age_cnt_speed(u32 state, u32 command);

u8 pp_synth_mcmd_age_cnt_speed(u32 state, u32 command)
{
    {
        u32 divisor;
        divisor = pp_ld_u32(command + 0 /*MacroCommand_8002245C.word*/ + 1 * 4u);
        if (divisor != 0)
            {
                pp_st_u16(state + 44 /*MacroState_8002245C.field2C*/, (u16)pp_div_u32(pp_ld_u32(state + 40 /*MacroState_8002245C.field28*/) >> 8, divisor));
            }
        else
            {
                pp_st_u16(state + 44 /*MacroState_8002245C.field2C*/, 0);
            }
        return 0;
    }
}

PPRet pp_thunk_synth_mcmd_age_cnt_speed(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_synth_mcmd_age_cnt_speed(a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_synth_mcmd_age_cnt_speed = { "synth_mcmd_age_cnt_speed", 0x8002245Cu, "ii", 'i', 8, pp_thunk_synth_mcmd_age_cnt_speed, 'g' };

/*
 * synth_mcmd_age_cnt_vel — SoundMacro command 0x39 (AGECNT_VEL): sets the
 * age counter (offset 0x28) to base + scale * velocity / 128 (velocity is
 * the voice's volume), limited to 60000.
 *
 * ROM: 0x800224B0 (100 bytes)
 */
#include "pp_rt.h"

u8 pp_synth_mcmd_age_cnt_vel(u32 state, u32 command);

u8 pp_synth_mcmd_age_cnt_vel(u32 state, u32 command)
{
    {
        u32 value;
        value = (u16)(pp_ld_u32(command + 0 /*MacroCommand_800224B0.word*/ + 0 * 4u) >> 16) + (((pp_ld_u32(command + 0 /*MacroCommand_800224B0.word*/ + 1 * 4u) & 65535) * (pp_ld_u32(state + 48 /*MacroState_800224B0.field30*/) >> 16)) >> 7);
        if (value > 60000)
            {
                pp_st_u32(state + 40 /*MacroState_800224B0.field28*/, 1966080000);
            }
        else
            {
                pp_st_u32(state + 40 /*MacroState_800224B0.field28*/, value << 15);
            }
        return 0;
    }
}

PPRet pp_thunk_synth_mcmd_age_cnt_vel(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_synth_mcmd_age_cnt_vel(a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_synth_mcmd_age_cnt_vel = { "synth_mcmd_age_cnt_vel", 0x800224B0u, "ii", 'i', 8, pp_thunk_synth_mcmd_age_cnt_vel, 'g' };

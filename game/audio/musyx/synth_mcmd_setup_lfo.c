/*
 * synth_mcmd_setup_lfo — SoundMacro command 0x50 (SETUP_LFO): sets the
 * period of LFO `n` (12-byte records from offset 0x168 of the voice) from a
 * time in milliseconds, and restarts its phase if it was already running.
 *
 * ROM: 0x80022C58 (124 bytes)
 */
#include "pp_rt.h"

u8 pp_synth_mcmd_setup_lfo(u32 state, u32 command);

u8 pp_synth_mcmd_setup_lfo(u32 state, u32 command)
{
    PP_FRAME(_fp, 8);
    {
        u8 index;
        u32 control;
        index = (u8)(pp_ld_u32(command + 0 /*MacroCommand_80022C58.word*/ + 0 * 4u) >> 8);
        pp_st_u32(_fp + 0, (u16)(pp_ld_u32(command + 0 /*MacroCommand_80022C58.word*/ + 0 * 4u) >> 16));
        pp_call_v(0x8001E930u, "i", "sndConvertMs", 1, pp_ai(_fp + 0));
        control = state + 360 * 1u + (u32)(s32)index * 12u;
        if (pp_ld_u32(control + 4 /*MacroControl_80022C58.field4*/) != 0)
            {
                pp_st_u32(control + 0 /*MacroControl_80022C58.field0*/, 0);
            }
        pp_st_u32(control + 4 /*MacroControl_80022C58.field4*/, pp_ld_u32(_fp + 0));
        return 0;
    }
}

PPRet pp_thunk_synth_mcmd_setup_lfo(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_synth_mcmd_setup_lfo(a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_synth_mcmd_setup_lfo = { "synth_mcmd_setup_lfo", 0x80022C58u, "ii", 'i', 8, pp_thunk_synth_mcmd_setup_lfo, 'g' };

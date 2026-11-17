/*
 * synth_mcmd_set_priority — SoundMacro command 0x36 (SET_PRIORITY): sets the
 * voice's priority with voiceSetPriority().
 *
 * ROM: 0x80022580 (44 bytes)
 */
#include "pp_rt.h"

u8 pp_synth_mcmd_set_priority(u32 state, u32 command);

u8 pp_synth_mcmd_set_priority(u32 state, u32 command)
{
    {
        pp_call_v(0x8001EF8Cu, "ii", "voiceSetPriority", 2, pp_ai(state), pp_ai((u8)(pp_ld_u32(command + 0 /*MacroCommand.word*/ + 0 * 4u) >> 8)));
        return 0;
    }
}

PPRet pp_thunk_synth_mcmd_set_priority(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_synth_mcmd_set_priority(a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_synth_mcmd_set_priority = { "synth_mcmd_set_priority", 0x80022580u, "ii", 'i', 8, pp_thunk_synth_mcmd_set_priority, 'g' };

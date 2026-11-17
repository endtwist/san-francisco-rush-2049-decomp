/*
 * synth_mcmd_vol_select — SoundMacro command 0x40 (VOLUME_SELECT): adds a
 * source to the voice's volume input (offset 196).
 *
 * ROM: 0x80023818 (44 bytes)
 */
#include "pp_rt.h"

u8 pp_synth_mcmd_vol_select(u32 state, u32 command);

u8 pp_synth_mcmd_vol_select(u32 state, u32 command)
{
    {
        pp_call_v(0x80023754u, "iiii", "synth_input_select", 4, pp_ai(state), pp_ai(state + 196 * 1u), pp_ai(command), pp_ai(2097152));
        return 0;
    }
}

PPRet pp_thunk_synth_mcmd_vol_select(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_synth_mcmd_vol_select(a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_synth_mcmd_vol_select = { "synth_mcmd_vol_select", 0x80023818u, "ii", 'i', 8, pp_thunk_synth_mcmd_vol_select, 'g' };

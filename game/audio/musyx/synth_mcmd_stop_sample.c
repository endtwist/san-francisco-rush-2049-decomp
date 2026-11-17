/*
 * synth_mcmd_stop_sample — SoundMacro command 0x11 (STOPSAMPLE): stops the
 * voice's hardware voice with hw_voice_quick_release().
 *
 * ROM: 0x80022A40 (56 bytes)
 */
#include "pp_rt.h"

u8 pp_synth_mcmd_stop_sample(u32 state, u32 command);

u8 pp_synth_mcmd_stop_sample(u32 state, u32 command)
{
    {
        pp_call_v(0x8001489Cu, "ii", "hw_voice_quick_release", 2, pp_ai(pp_ld_u32(state + 96 /*MacroState.field60*/) & 255), pp_ai(1));
        return 0;
    }
}

PPRet pp_thunk_synth_mcmd_stop_sample(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_synth_mcmd_stop_sample(a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_synth_mcmd_stop_sample = { "synth_mcmd_stop_sample", 0x80022A40u, "ii", 'i', 8, pp_thunk_synth_mcmd_stop_sample, 'g' };

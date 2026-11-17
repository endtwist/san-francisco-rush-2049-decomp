/*
 * synth_mcmd_envelope — SoundMacro command 0x0F (ENVELOPE): starts a volume
 * ramp from the voice's current volume.
 *
 * ROM: 0x80023520 (36 bytes)
 */
#include "pp_rt.h"

u8 pp_synth_mcmd_envelope(u32 state, u32 command);

u8 pp_synth_mcmd_envelope(u32 state, u32 command)
{
    {
        return (u8)pp_call_i(0x800233B0u, "iii", "synth_volume_ramp_start", 3, pp_ai(state), pp_ai(command), pp_ai(pp_ld_u32(state + 48 /*MacroState_80023520.field30*/)));
    }
}

PPRet pp_thunk_synth_mcmd_envelope(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_synth_mcmd_envelope(a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_synth_mcmd_envelope = { "synth_mcmd_envelope", 0x80023520u, "ii", 'i', 8, pp_thunk_synth_mcmd_envelope, 'g' };

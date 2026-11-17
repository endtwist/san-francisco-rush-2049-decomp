/*
 * synth_mcmd_end — SoundMacro command 0x00 (END): removes the voice from the
 * public id chains and frees it. Returns 1, which ends the voice's time
 * slice.
 *
 * ROM: 0x80021BC0 (48 bytes)
 */
#include "pp_rt.h"

u8 pp_synth_mcmd_end(u32 state, u32 command);

u8 pp_synth_mcmd_end(u32 state, u32 command)
{
    {
        pp_call_v(0x8001EB10u, "i", "vidRemoveVoiceReferences", 1, pp_ai(state));
        pp_call_v(0x8001F6ECu, "i", "voiceFree", 1, pp_ai(state));
        return 1;
    }
}

PPRet pp_thunk_synth_mcmd_end(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_synth_mcmd_end(a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_synth_mcmd_end = { "synth_mcmd_end", 0x80021BC0u, "ii", 'i', 8, pp_thunk_synth_mcmd_end, 'g' };

/*
 * synth_mcmd_wait_ms — SoundMacro command 0x07 (WAIT_MS): marks the
 * command's time as milliseconds and runs synth_mcmd_wait().
 *
 * ROM: 0x80021B9C (36 bytes)
 */
#include "pp_rt.h"

u8 pp_synth_mcmd_wait_ms(u32 state, u32 command);

u8 pp_synth_mcmd_wait_ms(u32 state, u32 command)
{
    {
        pp_st_u8(command + 6 * 1u, 1);
        return (u8)pp_call_i(0x8002193Cu, "ii", "synth_mcmd_wait", 2, pp_ai(state), pp_ai(command));
    }
}

PPRet pp_thunk_synth_mcmd_wait_ms(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_synth_mcmd_wait_ms(a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_synth_mcmd_wait_ms = { "synth_mcmd_wait_ms", 0x80021B9Cu, "ii", 'i', 8, pp_thunk_synth_mcmd_wait_ms, 'g' };

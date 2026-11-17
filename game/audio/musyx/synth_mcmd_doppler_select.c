/*
 * synth_mcmd_doppler_select — SoundMacro command 0x48 (DOPPLER_SELECT): adds
 * a source to the voice's doppler input (offset 268).
 *
 * ROM: 0x80023978 (44 bytes)
 */
#include "pp_rt.h"
#include "rom_calls.h"

u8 pp_synth_mcmd_doppler_select(u32 state, u32 command);

u8 pp_synth_mcmd_doppler_select(u32 state, u32 command)
{
    {
        synth_input_select(state, state + 268 * 1u, command, 536870912);
        return 0;
    }
}

PPRet pp_thunk_synth_mcmd_doppler_select(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_synth_mcmd_doppler_select(a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_synth_mcmd_doppler_select = { "synth_mcmd_doppler_select", 0x80023978u, "ii", 'i', 8, pp_thunk_synth_mcmd_doppler_select, 'g' };

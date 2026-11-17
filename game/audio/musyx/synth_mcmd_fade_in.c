/*
 * synth_mcmd_fade_in — SoundMacro command 0x14 (FADE_IN): starts a volume
 * ramp from volume 0.
 *
 * ROM: 0x80023544 (32 bytes)
 */
#include "pp_rt.h"
#include "rom_calls.h"

u8 pp_synth_mcmd_fade_in(u32 state, u32 command);

u8 pp_synth_mcmd_fade_in(u32 state, u32 command)
{
    {
        return (u8)synth_volume_ramp_start(state, command, 0);
    }
}

PPRet pp_thunk_synth_mcmd_fade_in(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_synth_mcmd_fade_in(a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_synth_mcmd_fade_in = { "synth_mcmd_fade_in", 0x80023544u, "ii", 'i', 8, pp_thunk_synth_mcmd_fade_in, 'g' };

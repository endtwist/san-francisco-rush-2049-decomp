/*
 * synth_mcmd_pitchwheel_select — SoundMacro command 0x42
 * (PITCHWHEEL_SELECT): adds a source to the voice's pitch wheel input
 * (offset 250).
 *
 * ROM: 0x80023870 (44 bytes)
 */
#include "pp_rt.h"
#include "rom_calls.h"

u8 pp_synth_mcmd_pitchwheel_select(u32 state, u32 command);

u8 pp_synth_mcmd_pitchwheel_select(u32 state, u32 command)
{
    {
        synth_input_select(state, state + 250 * 1u, command, 8388608);
        return 0;
    }
}

PPRet pp_thunk_synth_mcmd_pitchwheel_select(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_synth_mcmd_pitchwheel_select(a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_synth_mcmd_pitchwheel_select = { "synth_mcmd_pitchwheel_select", 0x80023870u, "ii", 'i', 8, pp_thunk_synth_mcmd_pitchwheel_select, 'g' };

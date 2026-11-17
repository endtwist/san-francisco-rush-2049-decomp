/*
 * inpGetVolume — MusyX input layer: returns a voice's volume input (default
 * controller 7), evaluated through synth_input_eval().
 *
 * ROM: 0x80021428 (32 bytes)
 */
#include "pp_rt.h"
#include "rom_calls.h"

u16 pp_inpGetVolume(u32 voice);

u16 pp_inpGetVolume(u32 voice)
{
    {
        return (u16)synth_input_eval(voice, voice + 196 * 1u);
    }
}

PPRet pp_thunk_inpGetVolume(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_inpGetVolume(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_inpGetVolume = { "inpGetVolume", 0x80021428u, "i", 'i', 16, pp_thunk_inpGetVolume, 'g' };

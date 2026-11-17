/*
 * synth_fx_ctrls_copy — MusyX: copies controllers 7, 10, 91, 128 and 132
 * (volume, pan, reverb, pitch wheel, doppler) from voice `source` to voice
 * `destination` with inpFXCopyCtrl().
 *
 * ROM: 0x8001B744 (124 bytes)
 */
#include "pp_rt.h"

void pp_synth_fx_ctrls_copy(u32 destination, u32 source);

void pp_synth_fx_ctrls_copy(u32 destination, u32 source)
{
    {
        pp_call_v(0x80020DA8u, "iii", "inpFXCopyCtrl", 3, pp_ai(7), pp_ai(destination), pp_ai(source));
        pp_call_v(0x80020DA8u, "iii", "inpFXCopyCtrl", 3, pp_ai(10), pp_ai(destination), pp_ai(source));
        pp_call_v(0x80020DA8u, "iii", "inpFXCopyCtrl", 3, pp_ai(91), pp_ai(destination), pp_ai(source));
        pp_call_v(0x80020DA8u, "iii", "inpFXCopyCtrl", 3, pp_ai(128), pp_ai(destination), pp_ai(source));
        pp_call_v(0x80020DA8u, "iii", "inpFXCopyCtrl", 3, pp_ai(132), pp_ai(destination), pp_ai(source));
    }
}

PPRet pp_thunk_synth_fx_ctrls_copy(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_synth_fx_ctrls_copy(a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_synth_fx_ctrls_copy = { "synth_fx_ctrls_copy", 0x8001B744u, "ii", 'v', 32, pp_thunk_synth_fx_ctrls_copy, 'g' };

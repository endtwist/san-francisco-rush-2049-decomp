/*
 * synth_fx_ctrls_copy — MusyX: copies controllers 7, 10, 91, 128 and 132
 * (volume, pan, reverb, pitch wheel, doppler) from voice `source` to voice
 * `destination` with inpFXCopyCtrl().
 *
 * ROM: 0x8001B744 (124 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "rom_calls.h"
#include "musyx_native.h"
void pp_inpFXCopyCtrl(u8 controller, VoiceState *destination, VoiceState *source);

void pp_synth_fx_ctrls_copy(VoiceState *destination, VoiceState *source);

void pp_synth_fx_ctrls_copy(VoiceState *destination, VoiceState *source)
{
    pp_inpFXCopyCtrl(7, destination, source);
    pp_inpFXCopyCtrl(10, destination, source);
    pp_inpFXCopyCtrl(91, destination, source);
    pp_inpFXCopyCtrl(128, destination, source);
    pp_inpFXCopyCtrl(132, destination, source);
}

PPRet pp_thunk_synth_fx_ctrls_copy(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_synth_fx_ctrls_copy((VoiceState *)nat_ptr(a[0].v.i), (VoiceState *)nat_ptr(a[1].v.i));
    return r;
}
const PPPortInfo pp_info_synth_fx_ctrls_copy = { "synth_fx_ctrls_copy", 0x8001B744u, "ii", 'v', 32, pp_thunk_synth_fx_ctrls_copy, 'g' };

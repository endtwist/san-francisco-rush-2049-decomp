/*
 * synth_fx_ctrls_copy — MusyX: copies controllers 7, 10, 91, 128 and 132
 * (volume, pan, reverb, pitch wheel, doppler) from voice `source` to voice
 * `destination` with inpFXCopyCtrl.
 *
 * ROM: 0x8001B744 (124 bytes)
 */
#include "native/types.h"
#include "musyx.h"


void synth_fx_ctrls_copy(VoiceState *destination, VoiceState *source)
{
    inpFXCopyCtrl(7, destination, source);
    inpFXCopyCtrl(10, destination, source);
    inpFXCopyCtrl(91, destination, source);
    inpFXCopyCtrl(128, destination, source);
    inpFXCopyCtrl(132, destination, source);
}

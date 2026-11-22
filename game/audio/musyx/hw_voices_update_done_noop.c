/*
 * hw_voices_update_done_noop — MusyX hardware layer: empty hook that
 * pp_synth_voices_update() calls after its last voice.
 *
 * ROM: 0x80014D14 (8 bytes)
 */
#include "pp_rt.h"
void pp_synth_voices_update(void);

void pp_hw_voices_update_done_noop(void)
{
}

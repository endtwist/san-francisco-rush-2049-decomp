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

PPRet pp_thunk_hw_voices_update_done_noop(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    (void)a; pp_hw_voices_update_done_noop();
    return r;
}
const PPPortInfo pp_info_hw_voices_update_done_noop = { "hw_voices_update_done_noop", 0x80014D14u, "", 'v', 32, pp_thunk_hw_voices_update_done_noop, 'o' };

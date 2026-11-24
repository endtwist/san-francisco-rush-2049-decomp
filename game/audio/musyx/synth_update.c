/*
 * synth_update — MusyX synth: runs one synth tick.
 *
 * When the mixer is configured (synth.frame_samples), works out the time step
 * per tick (from the subframe length and the output rate) and runs
 * pp_synth_voices_update().
 *
 * ROM: 0x8001B154 (124 bytes)
 */
#include "native/types.h"
#include "musyx.h"


void pp_synth_update(void)
{
    if (synth.frame_samples != 0) {
        synth_frame_ticks = (u32)pp_div_s32((s32)((u32)synth.frame_samples * 32000u), synth.mixer_rate) << 3;
        pp_synth_voices_update();
    }
}

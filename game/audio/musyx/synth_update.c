/*
 * synth_update — MusyX synth: runs one synth tick.
 *
 * When the mixer is configured (0x8004F808), works out the time step per
 * tick (0x8004BE90, from the subframe length and the output rate) and runs
 * pp_synth_voices_update().
 *
 * ROM: 0x8001B154 (124 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "rom_calls.h"
void pp_synth_voices_update(void);

void pp_synth_update(void);

void pp_synth_update(void)
{
    if (synth.frame_samples != 0) {
        ticks_04BE90 = (u32)pp_div_s32((s32)((u32)synth.frame_samples * 32000u), synth.mixer_rate) << 3;
        pp_synth_voices_update();
    }
}

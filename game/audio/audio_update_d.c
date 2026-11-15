/* gamecore/wave2/musyx/overrides/audio_update_d.c — HAND decompilation (wave 2, batch musyx).
 *   function : audio_update_d   ROM addr 0x800F8754   size 76
 *   why      : the only candidate (work/game/race/audio_update_d/base.c) is an empty stub.
 *              No parameters (ROM live-in: none). Calls func_800F857C with its IPA register
 *              parameter s0 = 0 (ipa_maps.txt "800F857C s0"), sound_handles_clear(1), stops the
 *              sound whose handle is at 0x8011472C and clears it, clears the byte 0x80114728.
 */
#include "pp_rt.h"

/* hand decompiled, not mechanically ported (marker for the mutation pass, tools/port/mutgate_w2.py body()) */
void pp_audio_update_d(void)
{
    pp_call_v(0x800F857Cu, "i", "func_800F857C", 1, pp_ai(0));
    pp_call_v(0x800B45BCu, "i", "sound_handles_clear", 1, pp_ai(1));
    if (pp_ld_u32(0x8011472Cu) != 0) {
        pp_call_v(0x800B358Cu, "i", "sound_stop", 1, pp_ai(pp_ld_u32(0x8011472Cu)));
        pp_st_u32(0x8011472Cu, 0);
    }
    pp_st_u8(0x80114728u, 0);
}

PPRet pp_thunk_audio_update_d(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_audio_update_d();
    return r;
}
const PPPortInfo pp_info_audio_update_d = { "audio_update_d", 0x800F8754u, "", 'v', 32, pp_thunk_audio_update_d, 'o' };

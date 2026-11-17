/*
 * music_stop — stops the current song and releases its resources.
 *
 * If a song is playing (handle 0x8011EAA0 is not -1), stops its sequence with
 * sndSeqStop, pops its sound group with sndPopGroup, releases the resource slot
 * held in 0x80151AD4 and sets the handle to -1.
 *
 * ROM: 0x80096238 (80 bytes)
 */
#include "pp_rt.h"

void pp_music_stop(void);

void pp_music_stop(void)
{
    {
        s32 new_var;
        if (pp_ld_s32(0x8011EAA0u) != -1)
            {
                new_var = pp_ld_s32(0x8011EAA0u);
                (s32)pp_call_i(0x80018E2Cu, "ii", "sndSeqStop", 2, pp_ai((u32)new_var), pp_ai((u32)pp_ld_s32(0x8011EAA0u)));
                (s32)pp_call_i(0x800154A4u, "", "sndPopGroup", 0);
                pp_call_v(0x80096130u, "i", "res_slot_release", 1, pp_ai((u32)pp_ld_s32(0x80151AD4u)));
                pp_st_s32(0x8011EAA0u, -1);
            }
    }
}

PPRet pp_thunk_music_stop(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_music_stop();
    return r;
}
const PPPortInfo pp_info_music_stop = { "music_stop", 0x80096238u, "", 'v', 32, pp_thunk_music_stop, 'g' };

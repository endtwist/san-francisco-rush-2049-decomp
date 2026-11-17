/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : music_stop
 *   ROM addr : 0x80096238   size: 80 bytes   image: game (0x80086A50)
 *   subsystem: audio
 *   source   : SFRush2049-decomp/src/blob/func_80096238.c (byte-matched; lock src/blob/func_80096238.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/audio/music_stop.c (see docs/058). */
#include "pp_rt.h"

void pp_music_stop(void);

/* music_stop @ 0x80096238: mechanically ported by port.py */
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

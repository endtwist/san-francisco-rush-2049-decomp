/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : audio_update_c
 *   ROM addr : 0x800F7E70   size: 64 bytes   image: game (0x80086A50)
 *   subsystem: audio
 *   source   : SFRush2049-decomp/src/blob/audio_update_c.c (byte-matched; lock src/blob/audio_update_c.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/audio_update_c.c (see docs/058). */
#include "pp_rt.h"

void pp_audio_update_c(void);

/* audio_update_c @ 0x800F7E70: mechanically ported by port.py */
void pp_audio_update_c(void)
{
    {
        pp_call_i(0x80002790u, "iii", "memset", 3, pp_ai((u32)(((u32)(0x80149428u)))), pp_ai((u32)(0)), pp_ai((u32)(16u)));
        pp_call_i(0x80002790u, "iii", "memset", 3, pp_ai((u32)(((u32)(0x8015256Cu)))), pp_ai((u32)(0)), pp_ai((u32)(4u)));
    }
}

PPRet pp_thunk_audio_update_c(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_audio_update_c();
    return r;
}
const PPPortInfo pp_info_audio_update_c = { "audio_update_c", 0x800F7E70u, "", 'v', 32, pp_thunk_audio_update_c, 'g' };

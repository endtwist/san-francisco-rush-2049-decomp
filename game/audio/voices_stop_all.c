/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : voices_stop_all
 *   ROM addr : 0x800958B8   size: 100 bytes   image: game (0x80086A50)
 *   subsystem: audio
 *   source   : SFRush2049-decomp/src/blob/func_800958B8.c (byte-matched; lock src/blob/func_800958B8.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/audio/voices_stop_all.c (see docs/058). */
#include "pp_rt.h"

void pp_voices_stop_all(void);

/* voices_stop_all @ 0x800958B8: mechanically ported by port.py */
void pp_voices_stop_all(void)
{
    {
        s32 i;
        for (i = 0; i < pp_ld_s32(0x801460F4u); i++)
            {
                if (pp_ld_s8(pp_ld_u32(0x80144C48u) + (u32)i * 24u + 0 /*.active*/))
                    {
                        pp_st_u8(pp_ld_u32(0x80144C48u) + (u32)i * 24u + 4 /*.flag*/, 1);
                    }
            }
        pp_st_u8(0x8011028Cu, 1);
    }
}

PPRet pp_thunk_voices_stop_all(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_voices_stop_all();
    return r;
}
const PPPortInfo pp_info_voices_stop_all = { "voices_stop_all", 0x800958B8u, "", 'v', 32, pp_thunk_voices_stop_all, 'g' };

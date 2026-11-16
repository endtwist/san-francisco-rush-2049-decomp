/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : sound_volume_helper
 *   ROM addr : 0x80095154   size: 68 bytes   image: game (0x80086A50)
 *   subsystem: audio
 *   source   : SFRush2049-decomp/src/blob/sound_volume_helper.c (byte-matched; lock src/blob/sound_volume_helper.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/sound_volume_helper.c (see docs/058). */
#include "pp_rt.h"

s32 pp_sound_volume_helper(u32 arg0);

/* sound_volume_helper @ 0x80095154: mechanically ported by port.py */
s32 pp_sound_volume_helper(u32 arg0)
{
    {
        if ((((pp_ld_s32(0x801174B4u) & 33554432)) && ((((s32)(pp_ld_s8(((u32)((((u32)(((u32)(arg0))) + (u32)((26)) * 1u))))))) != 0))))
            {
                pp_st_s8(((u32)((((u32)(((u32)(arg0))) + (u32)((26)) * 1u)))), ((s8)(0)));
                pp_call_v(0x80094EC8u, "i", "Input_ApplyPadConfig", 1, pp_ai((u32)(arg0)));
            }
        return 1;
    }
}

PPRet pp_thunk_sound_volume_helper(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_sound_volume_helper((u32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_sound_volume_helper = { "sound_volume_helper", 0x80095154u, "i", 'i', 32, pp_thunk_sound_volume_helper, 'g' };

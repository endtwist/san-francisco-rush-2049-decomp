/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : profile_track_get
 *   ROM addr : 0x800CDC3C   size: 112 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800CDC3C.c (byte-matched; lock src/blob/func_800CDC3C.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/save/profile_track_get.c (see docs/058). */
#include "pp_rt.h"

u8 pp_profile_track_get(u32 a0, s32 a1);

/* profile_track_get @ 0x800CDC3C: mechanically ported by port.py */
u8 pp_profile_track_get(u32 a0, s32 a1)
{
    {
        switch (a1)
            {
                case 6:
                    return pp_ld_u8(pp_ld_u32(pp_ld_u32(pp_ld_u32(a0 + 0 /*.mid*/) + 44 /*.inner*/)) + 96 /*.b96*/);
                case 4:
                    return pp_ld_u8(pp_ld_u32(pp_ld_u32(pp_ld_u32(a0 + 0 /*.mid*/) + 44 /*.inner*/)) + 112 /*.b112*/);
                case 5:
                    return pp_ld_u8(pp_ld_u32(pp_ld_u32(pp_ld_u32(a0 + 0 /*.mid*/) + 44 /*.inner*/)) + 132 /*.b132*/);
                default:
                    return pp_ld_u8(pp_ld_u32(pp_ld_u32(pp_ld_u32(a0 + 0 /*.mid*/) + 44 /*.inner*/)) + 76 /*.b76*/);
            }
    }
}

PPRet pp_thunk_profile_track_get(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_profile_track_get(a[0].v.i, (s32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_profile_track_get = { "profile_track_get", 0x800CDC3Cu, "ii", 'i', 8, pp_thunk_profile_track_get, 'g' };

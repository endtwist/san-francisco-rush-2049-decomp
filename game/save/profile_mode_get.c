/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : profile_mode_get
 *   ROM addr : 0x800CDED8   size: 20 bytes   image: game (0x80086A50)
 *   subsystem: frontend
 *   source   : SFRush2049-decomp/src/blob/func_800CDED8.c (byte-matched; lock src/blob/func_800CDED8.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/save/profile_mode_get.c (see docs/058). */
#include "pp_rt.h"

u8 pp_profile_mode_get(u32 arg0);

/* profile_mode_get @ 0x800CDED8: mechanically ported by port.py */
u8 pp_profile_mode_get(u32 arg0)
{
    {
        return pp_ld_u8(pp_ld_u32(pp_ld_u32(pp_ld_u32(arg0) + 44 * 1u)) + 71 * 1u);
    }
}

PPRet pp_thunk_profile_mode_get(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_profile_mode_get(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_profile_mode_get = { "profile_mode_get", 0x800CDED8u, "i", 'i', 8, pp_thunk_profile_mode_get, 'g' };

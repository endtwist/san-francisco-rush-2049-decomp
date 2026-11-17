/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : pak_present_get
 *   ROM addr : 0x800A361C   size: 36 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800A361C.c (byte-matched; lock src/blob/func_800A361C.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/save/pak_present_get.c (see docs/058). */
#include "pp_rt.h"

s8 pp_pak_present_get(s32 arg0);

/* pak_present_get @ 0x800A361C: mechanically ported by port.py */
s8 pp_pak_present_get(s32 arg0)
{
    {
        return pp_ld_s8(0x80144030u + (u32)(arg0 * 772) * 1u);
    }
}

PPRet pp_thunk_pak_present_get(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_pak_present_get((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_pak_present_get = { "pak_present_get", 0x800A361Cu, "i", 'i', 8, pp_thunk_pak_present_get, 'g' };

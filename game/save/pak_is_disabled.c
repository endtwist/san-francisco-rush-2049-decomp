/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : pak_is_disabled
 *   ROM addr : 0x8008A6A4   size: 44 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_8008A6A4.c (byte-matched; lock src/blob/func_8008A6A4.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/save/pak_is_disabled.c (see docs/058). */
#include "pp_rt.h"

s32 pp_pak_is_disabled(s32 arg0);

/* pak_is_disabled @ 0x8008A6A4: mechanically ported by port.py */
s32 pp_pak_is_disabled(s32 arg0)
{
    {
        return pp_ld_s8(0x80144031u + (u32)(arg0 * 772) * 1u) == 0;
    }
}

PPRet pp_thunk_pak_is_disabled(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_pak_is_disabled((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_pak_is_disabled = { "pak_is_disabled", 0x8008A6A4u, "i", 'i', 32, pp_thunk_pak_is_disabled, 'g' };

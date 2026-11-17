/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : path_section_next
 *   ROM addr : 0x800B9338   size: 112 bytes   image: game (0x80086A50)
 *   subsystem: physics
 *   source   : SFRush2049-decomp/src/blob/func_800B9338.c (byte-matched; lock src/blob/func_800B9338.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/track/path_section_next.c (see docs/058). */
#include "pp_rt.h"

s16 pp_path_section_next(s16 arg0, s16 arg1);

/* path_section_next @ 0x800B9338: mechanically ported by port.py */
s16 pp_path_section_next(s16 arg0, s16 arg1)
{
    {
        if (arg0 + 1 == pp_ld_u16(0x8012E5E8u + (u32)(arg1 * 8) * 1u))
            {
                return pp_ld_s16((u32)(pp_ld_s16(0x80151CE8u + 2 * 1u) * 80) * 1u + (0, 0x80151CE8u) + (u32)(arg1 * 2) * 1u + 48 * 1u);
            }
        return (s16)(((u32)arg0 & 4294967295u) + 1);
    }
}

PPRet pp_thunk_path_section_next(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_path_section_next((s16)a[0].v.i, (s16)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_path_section_next = { "path_section_next", 0x800B9338u, "ii", 'i', 16, pp_thunk_path_section_next, 'g' };

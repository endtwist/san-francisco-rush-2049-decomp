/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800CF604
 *   ROM addr : 0x800CF604   size: 152 bytes   image: game (0x80086A50)
 *   subsystem: race
 *   source   : SFRush2049-decomp/src/blob/func_800CF604.c (byte-matched; lock src/blob/func_800CF604.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/race/func_800CF604.c (see docs/058). */
#include "pp_rt.h"

s32 pp_func_800CF604(s16 arg0);

/* func_800CF604 @ 0x800CF604: mechanically ported by port.py */
s32 pp_func_800CF604(s16 arg0)
{
    {
        u32 p;
        p = 0x8014A250u + (u32)(arg0 * 2056) * 1u;
        return pp_ld_s8(0x80152B70u + (u32)(arg0 * 952) * 1u) == 0 && pp_ld_s8(p + 1600 * 1u) == 0 && pp_ld_s16(p + 1732 * 1u) == -1 && pp_ld_s8(p + 2027 * 1u) != 0 && pp_ld_s8(p + 2015 * 1u) == 0;
    }
}

PPRet pp_thunk_func_800CF604(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_func_800CF604((s16)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_800CF604 = { "func_800CF604", 0x800CF604u, "i", 'i', 32, pp_thunk_func_800CF604, 'g' };

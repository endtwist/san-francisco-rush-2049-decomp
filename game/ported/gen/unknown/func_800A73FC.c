/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800A73FC
 *   ROM addr : 0x800A73FC   size: 44 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800A73FC.c (byte-matched; lock src/blob/func_800A73FC.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800A73FC.c (see docs/058). */
#include "pp_rt.h"

s32 pp_func_800A73FC(s32 value);

/* func_800A73FC @ 0x800A73FC: mechanically ported by port.py */
s32 pp_func_800A73FC(s32 value)
{
    {
        if ((value <= 0))
            return ((s32)(pp_ld_u8(0x80146204u)));
        pp_st_u8(0x80146204u, ((u8)(value)));
        pp_st_u8(0x8017A63Cu, ((u8)(0)));
        return value;
    }
}

PPRet pp_thunk_func_800A73FC(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_func_800A73FC((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_800A73FC = { "func_800A73FC", 0x800A73FCu, "i", 'i', 32, pp_thunk_func_800A73FC, 'g' };

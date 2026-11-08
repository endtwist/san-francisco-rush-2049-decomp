/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800BE6A4
 *   ROM addr : 0x800BE6A4   size: 160 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800BE6A4.c (byte-matched; lock src/blob/func_800BE6A4.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800BE6A4.c (see docs/058). */
#include "pp_rt.h"

u32 pp_func_800BE6A4(u32 destination, u32 source);

/* func_800BE6A4 @ 0x800BE6A4: mechanically ported by port.py */
u32 pp_func_800BE6A4(u32 destination, u32 source)
{
    {
        u32 out;
        u32 in;
        u8 c;
        (out = (u32)(destination));
        (in = (u32)(source));
        if ((((s32)(pp_ld_u8(in))) == 255))
            {
                pp_st_u8((out++), pp_ld_u8((in++)));
                while (((((s32)(pp_ld_u8((in + (u32)(0) * 1u)))) != 0) || (((s32)(pp_ld_u8((in + (u32)(1) * 1u)))) != 0)))
                    {
                        pp_st_u8((out++), pp_ld_u8((in++)));
                        pp_st_u8((out++), pp_ld_u8((in++)));
                    }
                pp_st_u8((out++), ((u8)(0)));
                pp_st_u8(out, ((u8)(0)));
            }
        else
            {
                while ((((s32)((pp_st_u8((out++), pp_ld_u8((in++)))))) != 0))
                    {
                    }
            }
        return destination;
    }
}

PPRet pp_thunk_func_800BE6A4(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_func_800BE6A4((u32)a[0].v.i, (u32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_func_800BE6A4 = { "func_800BE6A4", 0x800BE6A4u, "ii", 'i', 32, pp_thunk_func_800BE6A4, 'g' };

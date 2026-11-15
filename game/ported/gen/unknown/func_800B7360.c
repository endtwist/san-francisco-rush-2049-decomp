/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800B7360
 *   ROM addr : 0x800B7360   size: 132 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800B7360.c (byte-matched; lock src/blob/func_800B7360.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800B7360.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800B7360(u8 a, u8 b, u8 c, u8 d);

/* func_800B7360 @ 0x800B7360: mechanically ported by port.py */
void pp_func_800B7360(u8 a, u8 b, u8 c, u8 d)
{
    {
        if (((((((s32)(a)) != ((s32)(pp_ld_u8((0x80149B48u + (u32)(0) * 1u))))) || (((s32)(b)) != ((s32)(pp_ld_u8((0x80149B48u + (u32)(1) * 1u)))))) || (((s32)(c)) != ((s32)(pp_ld_u8((0x80149B48u + (u32)(2) * 1u)))))) || (((s32)(d)) != ((s32)(pp_ld_u8((0x80149B48u + (u32)(3) * 1u)))))))
            {
                pp_st_u8((0x80149B48u + (u32)(0) * 1u), a);
                pp_st_u8((0x80149B48u + (u32)(1) * 1u), b);
                pp_st_u8((0x80149B48u + (u32)(2) * 1u), c);
                pp_st_u8((0x80149B48u + (u32)(3) * 1u), d);
                pp_st_s32(0x8012E6D0u, 0);
            }
    }
}

PPRet pp_thunk_func_800B7360(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800B7360((u8)a[0].v.i, (u8)a[1].v.i, (u8)a[2].v.i, (u8)a[3].v.i);
    return r;
}
const PPPortInfo pp_info_func_800B7360 = { "func_800B7360", 0x800B7360u, "iiii", 'v', 32, pp_thunk_func_800B7360, 'g' };

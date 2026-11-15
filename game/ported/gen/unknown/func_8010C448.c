/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_8010C448
 *   ROM addr : 0x8010C448   size: 320 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_8010C448.c (byte-matched; lock src/blob/func_8010C448.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_8010C448.c (see docs/058). */
#include "pp_rt.h"

s32 pp_func_8010C448(u32 slotp, u32 pos, u32 radiusp, u32 dist);

/* func_8010C448 @ 0x8010C448: mechanically ported by port.py */
s32 pp_func_8010C448(u32 slotp, u32 pos, u32 radiusp, u32 dist)
{
    PP_FRAME(_fp, 24);
    {
        f32 dsq;
        f32 gap;
        s16 slot = (s16)(pp_ld_s16(slotp));
        f32 radius = (f32)(pp_ld_f32(radiusp));
        u32 gc;
        if ((((s32)(pp_ld_s8(((0x8014A250u + (u32)(slot) * 2056u) + 2026 /*ModelDat.collidable*/)))) == 0))
            {
                return 0;
            }
        pp_st_f32(((_fp + 12) + (u32)(0) * 4u), pp_ld_f32((pos + (u32)(0) * 4u)));
        pp_st_f32(((_fp + 12) + (u32)(1) * 4u), pp_ld_f32((pos + (u32)(1) * 4u)));
        pp_st_f32(((_fp + 12) + (u32)(2) * 4u), pp_ld_f32((pos + (u32)(2) * 4u)));
        (gc = (u32)(0x80152818u));
        (gc += (u32)(((s32)(slot))) * 952u);
        pp_st_f32(((_fp + 0) + (u32)(0) * 4u), (pp_ld_f32(((gc + 8 /*GameCar.RWR*/) + (u32)(0) * 4u)) - pp_ld_f32(((_fp + 12) + (u32)(0) * 4u))));
        pp_st_f32(((_fp + 0) + (u32)(1) * 4u), (pp_ld_f32(((gc + 8 /*GameCar.RWR*/) + (u32)(1) * 4u)) - pp_ld_f32(((_fp + 12) + (u32)(1) * 4u))));
        pp_st_f32(((_fp + 0) + (u32)(2) * 4u), (pp_ld_f32(((gc + 8 /*GameCar.RWR*/) + (u32)(2) * 4u)) - pp_ld_f32(((_fp + 12) + (u32)(2) * 4u))));
        (dsq = (f32)(((pp_ld_f32(((_fp + 0) + (u32)(0) * 4u)) * pp_ld_f32(((_fp + 0) + (u32)(0) * 4u))) + (pp_ld_f32(((_fp + 0) + (u32)(2) * 4u)) * pp_ld_f32(((_fp + 0) + (u32)(2) * 4u))))));
        (radius = (f32)((f32)radius + (f32)(0x1.c000000000000p+1f)));
        (gap = (f32)((dsq - (radius * radius))));
        if (dist)
            {
                pp_st_f32(dist, gap);
            }
        if ((gap > 0x0.0p+0f))
            {
                return 0;
            }
        if (((pp_ld_f32(((_fp + 0) + (u32)(1) * 4u)) > (-0x1.0000000000000p+1f)) && (pp_ld_f32(((_fp + 0) + (u32)(1) * 4u)) < 0x1.2000000000000p+4f)))
            {
                return 1;
            }
        return 0;
    }
}

PPRet pp_thunk_func_8010C448(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_func_8010C448((u32)a[0].v.i, (u32)a[1].v.i, (u32)a[2].v.i, (u32)a[3].v.i);
    return r;
}
const PPPortInfo pp_info_func_8010C448 = { "func_8010C448", 0x8010C448u, "iiii", 'i', 32, pp_thunk_func_8010C448, 'g' };

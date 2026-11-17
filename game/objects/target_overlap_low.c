/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : target_overlap_low
 *   ROM addr : 0x8010C588   size: 320 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_8010C588.c (byte-matched; lock src/blob/func_8010C588.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/objects/target_overlap_low.c (see docs/058). */
#include "pp_rt.h"

s32 pp_target_overlap_low(u32 slotp, u32 pos, u32 radiusp, u32 dist);

/* target_overlap_low @ 0x8010C588: mechanically ported by port.py */
s32 pp_target_overlap_low(u32 slotp, u32 pos, u32 radiusp, u32 dist)
{
    PP_FRAME(_fp, 24);
    {
        f32 dsq;
        f32 gap;
        s16 slot = pp_ld_s16(slotp);
        f32 radius = pp_ld_f32(radiusp);
        u32 gc;
        if (pp_ld_s8(0x8014A250u + (u32)slot * 2056u + 2026 /*ModelDat.collidable*/) == 0)
            {
                return 0;
            }
        pp_st_f32(_fp + 12 + 0 * 4u, pp_ld_f32(pos + 0 * 4u));
        pp_st_f32(_fp + 12 + 1 * 4u, pp_ld_f32(pos + 1 * 4u));
        pp_st_f32(_fp + 12 + 2 * 4u, pp_ld_f32(pos + 2 * 4u));
        gc = 0x80152818u;
        gc += (u32)(s32)slot * 952u;
        pp_st_f32(_fp + 0 + 0 * 4u, pp_ld_f32(gc + 8 /*GameCar.RWR*/ + 0 * 4u) - pp_ld_f32(_fp + 12 + 0 * 4u));
        pp_st_f32(_fp + 0 + 1 * 4u, pp_ld_f32(gc + 8 /*GameCar.RWR*/ + 1 * 4u) - pp_ld_f32(_fp + 12 + 1 * 4u));
        pp_st_f32(_fp + 0 + 2 * 4u, pp_ld_f32(gc + 8 /*GameCar.RWR*/ + 2 * 4u) - pp_ld_f32(_fp + 12 + 2 * 4u));
        dsq = pp_ld_f32(_fp + 0 + 0 * 4u) * pp_ld_f32(_fp + 0 + 0 * 4u) + pp_ld_f32(_fp + 0 + 2 * 4u) * pp_ld_f32(_fp + 0 + 2 * 4u);
        radius = radius + 3.5f;
        gap = dsq - radius * radius;
        if (dist)
            {
                pp_st_f32(dist, gap);
            }
        if (gap > 0.0f)
            {
                return 0;
            }
        if (pp_ld_f32(_fp + 0 + 1 * 4u) > -2.0f && pp_ld_f32(_fp + 0 + 1 * 4u) < 4.0f)
            {
                return 1;
            }
        return 0;
    }
}

PPRet pp_thunk_target_overlap_low(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_target_overlap_low(a[0].v.i, a[1].v.i, a[2].v.i, a[3].v.i);
    return r;
}
const PPPortInfo pp_info_target_overlap_low = { "target_overlap_low", 0x8010C588u, "iiii", 'i', 32, pp_thunk_target_overlap_low, 'g' };

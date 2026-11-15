/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_8010C02C
 *   ROM addr : 0x8010C02C   size: 696 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_8010C02C.c (byte-matched; lock src/blob/func_8010C02C.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_8010C02C.c (see docs/058). */
#include "pp_rt.h"

s32 pp_func_8010C02C(u32 object, u32 index, u32 arg2, s32 arg3);

/* func_8010C02C @ 0x8010C02C: mechanically ported by port.py */
s32 pp_func_8010C02C(u32 object, u32 index, u32 arg2, s32 arg3)
{
    PP_FRAME(_fp, 40);
    {
        u32 car;
        u32 other;
        s32 mnum;
        f32 radius;
        f32 radius_squared;
        f32 distance;
        s32 i;
        s32 hit;
        (mnum = (s32)(((s32)(pp_ld_s16(index)))));
        (car = (u32)((0x8014A250u + (u32)(mnum) * 2056u)));
        (other = (u32)((pp_ld_u32(0x80150F38u) + (u32)(pp_ld_s8((object + 101 /*.index*/))) * 64u)));
        if ((!pp_ld_s8((car + 2026 /*.collidable*/))))
            {
                return 0;
            }
        pp_st_f32(((_fp + 0) + (u32)(0) * 4u), (pp_ld_f32(((car + 1940 /*.position*/) + (u32)(0) * 4u)) - pp_ld_f32(((other + 40 /*.position*/) + (u32)(0) * 4u))));
        pp_st_f32(((_fp + 0) + (u32)(1) * 4u), (pp_ld_f32(((car + 1940 /*.position*/) + (u32)(1) * 4u)) - pp_ld_f32(((other + 40 /*.position*/) + (u32)(1) * 4u))));
        pp_st_f32(((_fp + 0) + (u32)(2) * 4u), (pp_ld_f32(((car + 1940 /*.position*/) + (u32)(2) * 4u)) - pp_ld_f32(((other + 40 /*.position*/) + (u32)(2) * 4u))));
        for (((i = (s32)(0)), (distance = (f32)(((f32)(0x0.0p+0))))); (i < 3); (i++))
            {
                (distance = (f32)((f32)distance + (f32)((pp_ld_f32(((_fp + 0) + (u32)(i) * 4u)) * pp_ld_f32(((_fp + 0) + (u32)(i) * 4u))))));
            }
        (radius = (f32)((pp_ld_f32((pp_ld_u32((other + 0 /*.body*/)) + 24 /*.radius*/)) + pp_ld_f32((car + 1620 /*.radius*/)))));
        (radius_squared = (f32)((radius * radius)));
        if ((distance > radius_squared))
            {
                return 0;
            }
        for ((i = (s32)(0)); (i < 4); (i++))
            {
                pp_call_v(0x8009E820u, "iii", "func_8009E820", 3, pp_ai((u32)(((car + 244 /*.corners*/) + (u32)(i) * 12u))), pp_ai((u32)(((_fp + 12) + 0 /*.v*/))), pp_ai((u32)(((car + 1952 /*.basis*/) + (u32)(0) * 12u))));
                pp_st_f32((((_fp + 12) + 0 /*.c*/) + 0 /*.x*/), (pp_ld_f32(((car + 1940 /*.position*/) + (u32)(0) * 4u)) + pp_ld_f32((((_fp + 12) + 0 /*.c*/) + 0 /*.x*/))));
                pp_st_f32((((_fp + 12) + 0 /*.c*/) + 4 /*.y*/), (pp_ld_f32(((car + 1940 /*.position*/) + (u32)(1) * 4u)) + pp_ld_f32((((_fp + 12) + 0 /*.c*/) + 4 /*.y*/))));
                pp_st_f32((((_fp + 12) + 0 /*.c*/) + 8 /*.z*/), (pp_ld_f32(((car + 1940 /*.position*/) + (u32)(2) * 4u)) + pp_ld_f32((((_fp + 12) + 0 /*.c*/) + 8 /*.z*/))));
                ({ u32 _t1 = (((_fp + 12) + 0 /*.c*/) + 0 /*.x*/); pp_st_f32(_t1, (f32)((f32)pp_ld_f32(_t1) - (f32)(pp_ld_f32(((other + 40 /*.position*/) + (u32)(0) * 4u))))); });
                ({ u32 _t2 = (((_fp + 12) + 0 /*.c*/) + 4 /*.y*/); pp_st_f32(_t2, (f32)((f32)pp_ld_f32(_t2) - (f32)(pp_ld_f32(((other + 40 /*.position*/) + (u32)(1) * 4u))))); });
                ({ u32 _t3 = (((_fp + 12) + 0 /*.c*/) + 8 /*.z*/); pp_st_f32(_t3, (f32)((f32)pp_ld_f32(_t3) - (f32)(pp_ld_f32(((other + 40 /*.position*/) + (u32)(2) * 4u))))); });
                pp_call_v(0x800A61B0u, "iii", "func_800A61B0", 3, pp_ai((u32)(((_fp + 12) + 0 /*.v*/))), pp_ai((u32)((_fp + 24))), pp_ai((u32)(((other + 4 /*.basis*/) + (u32)(0) * 12u))));
                if (((pp_ld_f32(((_fp + 24) + (u32)(0) * 4u)) > pp_ld_f32((pp_ld_u32((other + 0 /*.body*/)) + 4 /*.xmax*/))) || (pp_ld_f32(((_fp + 24) + (u32)(0) * 4u)) < pp_ld_f32((pp_ld_u32((other + 0 /*.body*/)) + 0 /*.xmin*/)))))
                    {
                        (hit = (s32)(0));
                    }
                else
                    if (((pp_ld_f32(((_fp + 24) + (u32)(1) * 4u)) > pp_ld_f32((pp_ld_u32((other + 0 /*.body*/)) + 16 /*.ymax*/))) || (pp_ld_f32(((_fp + 24) + (u32)(1) * 4u)) < pp_ld_f32((pp_ld_u32((other + 0 /*.body*/)) + 20 /*.ymin*/)))))
                        {
                            (hit = (s32)(0));
                        }
                    else
                        if (((pp_ld_f32(((_fp + 24) + (u32)(2) * 4u)) > pp_ld_f32((pp_ld_u32((other + 0 /*.body*/)) + 8 /*.zmax*/))) || (pp_ld_f32(((_fp + 24) + (u32)(2) * 4u)) < pp_ld_f32((pp_ld_u32((other + 0 /*.body*/)) + 12 /*.zmin*/)))))
                            {
                                (hit = (s32)(0));
                            }
                        else
                            {
                                (hit = (s32)(1));
                            }
                if (hit)
                    {
                        pp_call_v(0x800FD9F8u, "iiiii", "random_float", 5, pp_ai((u32)(((s32)(car)))), pp_ai((u32)(car)), pp_ai((u32)(other)), pp_ai((u32)((_fp + 0))), pp_ai((u32)((_fp + 24))));
                        return 0;
                    }
            }
        return 0;
    }
}

PPRet pp_thunk_func_8010C02C(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_func_8010C02C((u32)a[0].v.i, (u32)a[1].v.i, (u32)a[2].v.i, (s32)a[3].v.i);
    return r;
}
const PPPortInfo pp_info_func_8010C02C = { "func_8010C02C", 0x8010C02Cu, "iiii", 'i', 32, pp_thunk_func_8010C02C, 'g' };

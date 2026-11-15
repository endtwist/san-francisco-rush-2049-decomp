/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800AB18C
 *   ROM addr : 0x800AB18C   size: 924 bytes   image: game (0x80086A50)
 *   subsystem: physics
 *   source   : SFRush2049-decomp/src/blob/func_800AB18C.c (byte-matched; lock src/blob/func_800AB18C.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800AB18C.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800AB18C(s32 index, u32 pos);

/* func_800AB18C @ 0x800AB18C: mechanically ported by port.py */
void pp_func_800AB18C(s32 index, u32 pos)
{
    {
        u32 view;
        u32 region;
        u32 nearest;
        s16 dist;
        s16 closest;
        f32 dx;
        f32 dz;
        f32 ratio;
        if (pp_ld_s8(0x8013F1D8u))
            {
                (view = (u32)(((u32)(((((s32)(0x8017A510u)) + (index * 72)))))));
                pp_st_u16((view + 64 /*.near_clip*/), ((u16)(pp_ld_s16(((0x8011E810u + (u32)(pp_ld_s16(0x8014A108u)) * 8u) + (u32)(pp_ld_s8(0x8013F1D8u)) * 2u)))));
                pp_st_u16((view + 66 /*.far_clip*/), ((u16)(1000)));
                pp_st_f32((view + 60 /*.fog*/), ((f32)(pp_ld_s16(((0x8011E7F0u + (u32)(pp_ld_s16(0x8014A108u)) * 8u) + (u32)(pp_ld_s8(0x8013F1D8u)) * 2u)))));
                pp_st_f32(0x80151AA0u, pp_ld_f32(((0x8011E7A8u + (u32)(pp_ld_s16(0x8014A108u)) * 16u) + (u32)(pp_ld_s8(0x8013F1D8u)) * 4u)));
                (region = (u32)(pp_ld_u32((0x8011E76Cu + (u32)(pp_ld_s8(0x8014978Cu)) * 4u))));
                if (region)
                    {
                        (nearest = (u32)(((u32)(0))));
                        (closest = (s16)(((s16)(32767))));
                        while (pp_ld_s16((region + 4 /*.radius*/)))
                            {
                                (dx = (f32)((((f32)(((s32)(pp_ld_s16((region + 0 /*.x*/)))))) - pp_ld_f32((pos + (u32)(0) * 4u)))));
                                (dz = (f32)((((f32)(((s32)(pp_ld_s16((region + 2 /*.z*/)))))) - pp_ld_f32((pos + (u32)(2) * 4u)))));
                                (dist = (s16)(pp_f2i_s16(sqrtf(((dx * dx) + (dz * dz))))));
                                if (((((s32)(dist)) < ((s32)(pp_ld_s16((region + 4 /*.radius*/))))) && (((s32)(dist)) < ((s32)(closest)))))
                                    {
                                        (nearest = (u32)(region));
                                        (closest = (s16)(dist));
                                    }
                                ({ u32 _o = region; region += 12u; _o; });
                            }
                        if (nearest)
                            {
                                if ((((f32)(((s32)(pp_ld_s16((nearest + 4 /*.radius*/)))))) <= pp_ld_f32((view + 60 /*.fog*/))))
                                    {
                                        (ratio = (f32)((((f32)(closest)) / ((f32)(((s32)(pp_ld_s16((nearest + 4 /*.radius*/)))))))));
                                    }
                                else
                                    {
                                        if ((((f32)(((s32)(closest)))) < (pp_ld_f32((view + 60 /*.fog*/)) - ((f32)(((s32)(pp_ld_s16((nearest + 10 /*.fog*/)))))))))
                                            {
                                                (ratio = (f32)((((f32)(((s32)(closest)))) / ((pp_ld_f32((view + 60 /*.fog*/)) - ((f32)(((s32)(pp_ld_s16((nearest + 10 /*.fog*/)))))))))));
                                            }
                                        else
                                            {
                                                return;
                                            }
                                    }
                                pp_st_u16((view + 64 /*.near_clip*/), pp_f2i_u16((((f32)(((s32)(pp_ld_s16((nearest + 6 /*.near_clip*/)))))) + (ratio * ((f32)(((((s32)(pp_ld_u16((view + 64 /*.near_clip*/)))) - ((s32)(pp_ld_s16((nearest + 6 /*.near_clip*/))))))))))));
                                pp_st_u16((view + 66 /*.far_clip*/), pp_f2i_u16((((f32)(((s32)(pp_ld_s16((nearest + 8 /*.far_clip*/)))))) + (ratio * ((f32)(((((s32)(pp_ld_u16((view + 66 /*.far_clip*/)))) - ((s32)(pp_ld_s16((nearest + 8 /*.far_clip*/))))))))))));
                                if ((((s32)(pp_ld_u16((view + 64 /*.near_clip*/)))) > (((s32)(pp_ld_u16((view + 66 /*.far_clip*/)))) - 4)))
                                    {
                                        pp_st_u16((view + 64 /*.near_clip*/), ((u16)((((s32)(pp_ld_u16((view + 66 /*.far_clip*/)))) - 4))));
                                    }
                                pp_st_f32((view + 60 /*.fog*/), (((f32)(((s32)(pp_ld_s16((nearest + 10 /*.fog*/)))))) + (ratio * ((pp_ld_f32((view + 60 /*.fog*/)) - ((f32)(((s32)(pp_ld_s16((nearest + 10 /*.fog*/)))))))))));
                                pp_st_f32(0x80151AA0u, (((f32)(((s32)(pp_ld_s16((nearest + 10 /*.fog*/)))))) + (ratio * ((pp_ld_f32(0x80151AA0u) - ((f32)(((s32)(pp_ld_s16((nearest + 10 /*.fog*/)))))))))));
                            }
                    }
            }
    }
}

PPRet pp_thunk_func_800AB18C(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800AB18C((s32)a[0].v.i, (u32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_func_800AB18C = { "func_800AB18C", 0x800AB18Cu, "ii", 'v', 32, pp_thunk_func_800AB18C, 'g' };

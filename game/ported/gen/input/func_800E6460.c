/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800E6460
 *   ROM addr : 0x800E6460   size: 956 bytes   image: game (0x80086A50)
 *   subsystem: input
 *   source   : SFRush2049-decomp/src/blob/groups/func_800E681C/group.c (byte-matched; lock src/blob/groups/func_800E681C/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800E6460.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800E6460(u32 st, u32 in);

/* func_800E6460 @ 0x800E6460: mechanically ported by port.py */
void pp_func_800E6460(u32 st, u32 in)
{
    {
        f32 q;
        if ((((s32)(pp_ld_s8(0x8013FECBu))) != 0))
            {
                pp_st_f32((st + 1836 /*.throttle*/), 0x0.0p+0f);
                pp_st_f32((st + 1832 /*.brake*/), 0x0.0p+0f);
                return;
            }
        if (((pp_ld_u32(((in + 24 /*.map*/) + (u32)(0) * 4u)) == ((u32)(19))) || (pp_ld_u32(((in + 24 /*.map*/) + (u32)(0) * 4u)) == ((u32)(25)))))
            {
                pp_st_f32((st + 1836 /*.throttle*/), pp_ld_f32(((0x80140620u + (u32)(pp_ld_u8((in + 1 /*.pad*/))) * 8u) + (u32)(1) * 4u)));
                if ((pp_ld_f32((st + 1836 /*.throttle*/)) < 0x0.0p+0f))
                    {
                        pp_st_f32((st + 1836 /*.throttle*/), 0x0.0p+0f);
                    }
            }
        else
            if ((pp_ld_u32(((in + 24 /*.map*/) + (u32)(0) * 4u)) == ((u32)(21))))
                {
                    pp_st_f32((st + 1836 /*.throttle*/), (((f32)(((u32)(pp_ld_u8(((0x80156CF0u + (u32)(pp_ld_u8((in + 1 /*.pad*/))) * 16u) + 12 /*.throttle*/)))))) / 0x1.fe00000000000p+7f));
                }
            else
                if ((pp_ld_u32(((in + 24 /*.map*/) + (u32)(0) * 4u)) == ((u32)(22))))
                    {
                        pp_st_f32((st + 1836 /*.throttle*/), (((f32)(((u32)(pp_ld_u8(((0x80156CF0u + (u32)(pp_ld_u8((in + 1 /*.pad*/))) * 16u) + 13 /*.brake*/)))))) / 0x1.fe00000000000p+7f));
                    }
                else
                    if ((pp_ld_u32((0x8013FED0u + (u32)(pp_ld_u8((in + 1 /*.pad*/))) * 4u)) & pp_ld_u32(((in + 24 /*.map*/) + (u32)(0) * 4u))))
                        {
                            pp_st_f32((st + 1836 /*.throttle*/), 0x1.0000000000000p+0f);
                        }
                    else
                        {
                            pp_st_f32((st + 1836 /*.throttle*/), 0x0.0p+0f);
                        }
        if ((pp_ld_u32((0x8013FED0u + (u32)(pp_ld_u8((in + 1 /*.pad*/))) * 4u)) & pp_ld_u32(((in + 24 /*.map*/) + (u32)(5) * 4u))))
            {
                pp_st_f32((st + 1836 /*.throttle*/), 0x1.0000000000000p+0f);
            }
        if ((((s32)(pp_ld_s8(0x8013F2FCu))) != 0))
            {
                pp_st_f32((st + 1832 /*.brake*/), 0x0.0p+0f);
            }
        else
            if (((pp_ld_u32(((in + 24 /*.map*/) + (u32)(1) * 4u)) == ((u32)(19))) || (pp_ld_u32(((in + 24 /*.map*/) + (u32)(1) * 4u)) == ((u32)(25)))))
                {
                    pp_st_f32((st + 1832 /*.brake*/), (-pp_ld_f32(((0x80140620u + (u32)(pp_ld_u8((in + 1 /*.pad*/))) * 8u) + (u32)(1) * 4u))));
                    if ((pp_ld_f32((st + 1832 /*.brake*/)) < pp_ld_f32(0x801244ACu)))
                        {
                            pp_st_f32((st + 1832 /*.brake*/), 0x0.0p+0f);
                        }
                }
            else
                if ((pp_ld_u32(((in + 24 /*.map*/) + (u32)(1) * 4u)) == ((u32)(21))))
                    {
                        pp_st_f32((st + 1832 /*.brake*/), (((f32)(((u32)(pp_ld_u8(((0x80156CF0u + (u32)(pp_ld_u8((in + 1 /*.pad*/))) * 16u) + 12 /*.throttle*/)))))) / 0x1.fe00000000000p+7f));
                    }
                else
                    if ((pp_ld_u32(((in + 24 /*.map*/) + (u32)(1) * 4u)) == ((u32)(22))))
                        {
                            pp_st_f32((st + 1832 /*.brake*/), (((f32)(((u32)(pp_ld_u8(((0x80156CF0u + (u32)(pp_ld_u8((in + 1 /*.pad*/))) * 16u) + 13 /*.brake*/)))))) / 0x1.fe00000000000p+7f));
                        }
                    else
                        if ((pp_ld_u32((0x8013FED0u + (u32)(pp_ld_u8((in + 1 /*.pad*/))) * 4u)) & pp_ld_u32(((in + 24 /*.map*/) + (u32)(1) * 4u))))
                            {
                                pp_st_f32((st + 1832 /*.brake*/), 0x1.0000000000000p+0f);
                            }
                        else
                            {
                                pp_st_f32((st + 1832 /*.brake*/), 0x0.0p+0f);
                            }
        if (((pp_ld_f32((st + 1836 /*.throttle*/)) * 0x1.e000000000000p+3f) < 0x0.0p+0f))
            {
                (q = (f32)(((pp_ld_f32((st + 1836 /*.throttle*/)) * 0x1.e000000000000p+3f) - 0x1.0000000000000p-1f)));
            }
        else
            {
                (q = (f32)(((pp_ld_f32((st + 1836 /*.throttle*/)) * 0x1.e000000000000p+3f) + 0x1.0000000000000p-1f)));
            }
        pp_st_f32((st + 1836 /*.throttle*/), (((f32)(pp_f2i_s32(q))) / ((f32)(15))));
        if (((pp_ld_f32((st + 1832 /*.brake*/)) * 0x1.e000000000000p+3f) < 0x0.0p+0f))
            {
                (q = (f32)(((pp_ld_f32((st + 1832 /*.brake*/)) * 0x1.e000000000000p+3f) - 0x1.0000000000000p-1f)));
            }
        else
            {
                (q = (f32)(((pp_ld_f32((st + 1832 /*.brake*/)) * 0x1.e000000000000p+3f) + 0x1.0000000000000p-1f)));
            }
        pp_st_f32((st + 1832 /*.brake*/), (((f32)(pp_f2i_s32(q))) / ((f32)(15))));
    }
}

PPRet pp_thunk_func_800E6460(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800E6460((u32)a[0].v.i, (u32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_func_800E6460 = { "func_800E6460", 0x800E6460u, "ii", 'v', 32, pp_thunk_func_800E6460, 'g' };

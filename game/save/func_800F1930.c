/* GENERATED FILE — build output of tools/port2/loop/gen.py. DO NOT EDIT.
 *   function : func_800F1930
 *   ROM addr : 0x800F1930   size: 980 bytes   batch: wave2/loop
 *   source   : SFRush2049-decomp/cloud/work/frontier/dot_billboard_context_20261005/group/func_800F1930.c:func_800F1930 (attempt candidate, NOT byte-matched; sliced)
 *   generator: port.py 1.1 (c17a3b7533) via tools/port2 pre-pass
 * Bar: behavioural identity with the ROM (gamecore/wave2/loop/test.sh oracle).
 * Hand fixes go in gamecore/wave2/loop/overrides/func_800F1930.c. */
#include "pp_rt.h"

void pp_func_800F1930(void);

/* func_800F1930 @ 0x800F1930: mechanically ported by port.py */
void pp_func_800F1930(void)
{
    {
        s32 finished;
        while (((pp_ld_s32(0x80144DA0u) == 1) || ((((pp_ld_s32(0x80144DA0u) == 2) && (pp_ld_s32((0x801461C0u + (u32)(pp_ld_s8(0x801460C0u)) * 4u)) != 0)) && (pp_ld_s32((0x801461C0u + (u32)(pp_ld_s8(0x801460C0u)) * 4u)) != 1)))))
            {
                ({ u32 _t1 = 0x80144DA0u; s32 _o = pp_ld_s32(_t1); s32 _n = (s32)(_o - 1); pp_st_s32(_t1, _n); _o; });
                if ((pp_ld_s32(0x80144DA0u) < 0))
                    pp_st_s32(0x80144DA0u, 3);
            }
        if (((((s32)(pp_ld_s8(0x801460FCu))) == 1) && ((pp_ld_u32(0x80156944u) & ((u32)(12288))))))
            {
                if ((pp_ld_u32(0x8015694Cu) & ((u32)(12288))))
                    pp_st_s8(0x80146131u, ((s8)((!pp_ld_s8(0x80146131u)))));
            }
        else
            if (((pp_ld_s32(0x80144DA0u) == 0) && ((pp_ld_u32(0x80156944u) & ((u32)(12288))))))
                {
                    if ((pp_ld_u32(0x8015694Cu) & ((u32)(4096))))
                        {
                            ({ u32 _t2 = 0x801460C0u; s8 _o = pp_ld_s8(_t2); s8 _n = (s8)(_o - 1); pp_st_s8(_t2, _n); _o; });
                            if ((((s32)(pp_ld_s8(0x801460C0u))) < 0))
                                pp_st_s8(0x801460C0u, ((s8)(3)));
                        }
                    else
                        if ((pp_ld_u32(0x8015694Cu) & ((u32)(8192))))
                            {
                                ({ u32 _t3 = 0x801460C0u; s8 _o = pp_ld_s8(_t3); s8 _n = (s8)(_o + 1); pp_st_s8(_t3, _n); _o; });
                                if ((((s32)(pp_ld_s8(0x801460C0u))) > 3))
                                    pp_st_s8(0x801460C0u, ((s8)(0)));
                            }
                }
            else
                if ((pp_ld_u32(0x8015694Cu) & ((u32)(3072))))
                    {
                        if ((pp_ld_u32(0x8015694Cu) & ((u32)(1024))))
                            {
                                do
                                    {
                                        ({ u32 _t4 = 0x80144DA0u; s32 _o = pp_ld_s32(_t4); s32 _n = (s32)(_o - 1); pp_st_s32(_t4, _n); _o; });
                                        if ((pp_ld_s32(0x80144DA0u) < 0))
                                            pp_st_s32(0x80144DA0u, 3);
                                    }
                                while (((pp_ld_s32(0x80144DA0u) == 1) || ((((pp_ld_s32(0x80144DA0u) == 2) && (pp_ld_s32((0x801461C0u + (u32)(pp_ld_s8(0x801460C0u)) * 4u)) != 0)) && (pp_ld_s32((0x801461C0u + (u32)(pp_ld_s8(0x801460C0u)) * 4u)) != 1)))));
                            }
                        else
                            if ((pp_ld_u32(0x8015694Cu) & ((u32)(2048))))
                                {
                                    do
                                        {
                                            ({ u32 _t5 = 0x80144DA0u; s32 _o = pp_ld_s32(_t5); s32 _n = (s32)(_o + 1); pp_st_s32(_t5, _n); _o; });
                                            if ((pp_ld_s32(0x80144DA0u) > 3))
                                                pp_st_s32(0x80144DA0u, 0);
                                        }
                                    while (((pp_ld_s32(0x80144DA0u) == 1) || ((((pp_ld_s32(0x80144DA0u) == 2) && (pp_ld_s32((0x801461C0u + (u32)(pp_ld_s8(0x801460C0u)) * 4u)) != 0)) && (pp_ld_s32((0x801461C0u + (u32)(pp_ld_s8(0x801460C0u)) * 4u)) != 1)))));
                                }
                    }
                else
                    if ((pp_ld_u32(0x8015694Cu) & ((u32)(3))))
                        {
                            (finished = (s32)(0));
                            if ((((s32)(pp_ld_s8(0x801460F0u))) == 1))
                                {
                                    pp_st_s8(0x801460F0u, ((s8)(0)));
                                }
                            else
                                if ((((s32)(pp_ld_s8(0x801460FCu))) == 1))
                                    {
                                        if ((((pp_ld_u32(0x8015694Cu) & ((u32)(2)))) && (((s32)(pp_ld_s8(0x80146131u))) == 1)))
                                            {
                                                if (((s32)pp_call_i(0x800CC040u, "iiii", "func_800CC040", 4, pp_ai((u32)(((s32)(pp_ld_s8(0x801460C0u))))), pp_ai((u32)(pp_ld_u32(0x8014A160u))), pp_ai((u32)(pp_ld_u32(0x801461A8u))), pp_ai((u32)(0)))))
                                                    {
                                                        pp_st_s8(0x80146148u, ((s8)(1)));
                                                    }
                                            }
                                        pp_st_s8(0x801460FCu, ((s8)(0)));
                                    }
                                else
                                    if ((((s32)(pp_ld_s8(0x80146148u))) == 1))
                                        {
                                            pp_st_s8(0x80146148u, ((s8)(0)));
                                            (finished = (s32)(1));
                                        }
                                    else
                                        if ((((pp_ld_u32(0x8015694Cu) & ((u32)(2)))) && (pp_ld_s32(0x80144DA0u) == 2)))
                                            {
                                                if ((pp_ld_s32((0x801461C0u + (u32)(pp_ld_s8(0x801460C0u)) * 4u)) == 0))
                                                    {
                                                        if (((s32)pp_call_i(0x800CC040u, "iiii", "func_800CC040", 4, pp_ai((u32)(((s32)(pp_ld_s8(0x801460C0u))))), pp_ai((u32)(pp_ld_u32(0x8014A160u))), pp_ai((u32)(pp_ld_u32(0x801461A8u))), pp_ai((u32)(0)))))
                                                            {
                                                                pp_st_s8(0x80146148u, ((s8)(1)));
                                                            }
                                                    }
                                                else
                                                    if ((pp_ld_s32((0x801461C0u + (u32)(pp_ld_s8(0x801460C0u)) * 4u)) == 1))
                                                        {
                                                            pp_st_s8(0x801460FCu, ((s8)(1)));
                                                            pp_st_s8(0x80146131u, ((s8)(0)));
                                                            pp_st_s8(0x80146148u, ((s8)(0)));
                                                        }
                                                    else
                                                        if ((pp_ld_s32((0x801461C0u + (u32)(pp_ld_s8(0x801460C0u)) * 4u)) == 2))
                                                            {
                                                                pp_st_s8(0x801460F0u, ((s8)(1)));
                                                            }
                                            }
                            if ((pp_ld_s32(0x80144DA0u) == 3))
                                {
                                    ((s32)pp_call_i(0x800CC040u, "iiii", "func_800CC040", 4, pp_ai((u32)(((s32)(pp_ld_s8(0x801460C0u))))), pp_ai((u32)(pp_ld_u32(0x8014A160u))), pp_ai((u32)(pp_ld_u32(0x801461A8u))), pp_ai((u32)(1))));
                                    pp_st_u32(0x801461A8u, ((u32)(0)));
                                    (finished = (s32)(1));
                                }
                            if ((finished == 1))
                                pp_call_v(0x800F1210u, "i", "func_800F1210", 1, pp_ai((u32)(5)));
                        }
        pp_call_v(0x800F0F44u, "i", "func_800F0F44", 1, pp_ai((u32)(((s32)(pp_ld_s8(0x801460C0u))))));
    }
}

PPRet pp_thunk_func_800F1930(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800F1930();
    return r;
}
const PPPortInfo pp_info_func_800F1930 = { "func_800F1930", 0x800F1930u, "", 'v', 32, pp_thunk_func_800F1930, 'g' };

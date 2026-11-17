/*
 * results_sort — orders the players for the results screen.
 *
 * Starts the order table 0x80143F54 as 0, 1, 2 and so on for the 0x80151AD0 players. For game mode 4 it bubble-sorts the human players by the key at +20 of the 120-byte records at 0x80152038, largest first, and counts
 * ties with the leader (0x80150B60 and the byte flags 0x80150B68 + i); mode 6 does the same with its own key; the other modes sort by race result.
 *
 * ROM: 0x800F7F3C (1396 bytes)
 */
#include "pp_rt.h"

void pp_results_sort(void);

void pp_results_sort(void)
{
    {
        s32 i;
        s32 j;
        s8 a;
        s8 b;
        for (i = 0; i < pp_ld_s16(0x80151AD0u); i++)
            {
                pp_st_s8(0x80143F54u + (u32)i * 1u, (s8)i);
            }
        if (pp_ld_s32(0x8014A110u) == 4)
            {
                s16 ia;
                s16 ib;
                s16 f;
                s16 c;
                for (i = 0; i < pp_ld_s16(0x8014A108u) - 1; i++)
                    {
                        for (j = 0; j < pp_ld_s16(0x8014A108u) - 1; j++)
                            {
                                a = pp_ld_s8(0x80143F54u + (u32)j * 1u);
                                b = pp_ld_s8(0x80143F54u + (u32)(j + 1) * 1u);
                                ia = pp_ld_s16(0x8014A250u + (u32)a * 2056u + 1990 /*.idx*/);
                                ib = pp_ld_s16(0x8014A250u + (u32)b * 2056u + 1990 /*.idx*/);
                                if (pp_ld_s32(0x80152038u + (u32)ia * 120u + 20 /*.key*/) < pp_ld_s32(0x80152038u + (u32)ib * 120u + 20 /*.key*/))
                                    {
                                        pp_st_s8(0x80143F54u + (u32)(j + 1) * 1u, a);
                                        pp_st_s8(0x80143F54u + (u32)j * 1u, b);
                                    }
                            }
                    }
                for (i = 1; i < pp_ld_s16(0x8014A108u); i++)
                    {
                        f = pp_ld_s16(0x8014A250u + (u32)pp_ld_s8(0x80143F54u + 0 * 1u) * 2056u + 1990 /*.idx*/);
                        c = pp_ld_s16(0x8014A250u + (u32)pp_ld_s8(0x80143F54u + (u32)i * 1u) * 2056u + 1990 /*.idx*/);
                        if (pp_ld_s32(0x80152038u + (u32)f * 120u + 20 /*.key*/) == pp_ld_s32(0x80152038u + (u32)c * 120u + 20 /*.key*/))
                            {
                                pp_st_s32(0x80150B60u, pp_ld_s32(0x80150B60u) + 1);
                                pp_st_s8(0x80150B68u + (u32)i * 1u, 1);
                            }
                    }
            }
        else
            if (pp_ld_s32(0x8014A110u) == 6)
                {
                    s16 ia;
                    s16 ib;
                    s16 f;
                    s16 c;
                    for (i = 0; i < pp_ld_s16(0x8014A108u) - 1; i++)
                        {
                            for (j = 0; j < pp_ld_s16(0x8014A108u) - 1; j++)
                                {
                                    a = pp_ld_s8(0x80143F54u + (u32)j * 1u);
                                    b = pp_ld_s8(0x80143F54u + (u32)(j + 1) * 1u);
                                    ia = pp_ld_s16(0x8014A250u + (u32)a * 2056u + 1990 /*.idx*/);
                                    ib = pp_ld_s16(0x8014A250u + (u32)b * 2056u + 1990 /*.idx*/);
                                    if (pp_ld_s8(0x80152818u + (u32)ia * 952u + 931 /*.b931*/) < pp_ld_s8(0x80152818u + (u32)ib * 952u + 931 /*.b931*/))
                                        {
                                            pp_st_s8(0x80143F54u + (u32)(j + 1) * 1u, a);
                                            pp_st_s8(0x80143F54u + (u32)j * 1u, b);
                                        }
                                }
                        }
                    for (i = 0; i < pp_ld_s16(0x8014A108u) - 1; i++)
                        {
                            for (j = 0; j < pp_ld_s16(0x8014A108u) - 1; j++)
                                {
                                    a = pp_ld_s8(0x80143F54u + (u32)j * 1u);
                                    b = pp_ld_s8(0x80143F54u + (u32)(j + 1) * 1u);
                                    ia = pp_ld_s16(0x8014A250u + (u32)a * 2056u + 1990 /*.idx*/);
                                    ib = pp_ld_s16(0x8014A250u + (u32)b * 2056u + 1990 /*.idx*/);
                                    if (pp_ld_s8(0x8015256Cu + (u32)pp_ld_s8(0x8012E67Cu + (u32)ia * 1u) * 1u) < pp_ld_s8(0x8015256Cu + (u32)pp_ld_s8(0x8012E67Cu + (u32)ib * 1u) * 1u))
                                        {
                                            pp_st_s8(0x80143F54u + (u32)(j + 1) * 1u, a);
                                            pp_st_s8(0x80143F54u + (u32)j * 1u, b);
                                        }
                                }
                        }
                    for (i = 1; i < pp_ld_s16(0x8014A108u); i++)
                        {
                            f = pp_ld_s16(0x8014A250u + (u32)pp_ld_s8(0x80143F54u + 0 * 1u) * 2056u + 1990 /*.idx*/);
                            c = pp_ld_s16(0x8014A250u + (u32)pp_ld_s8(0x80143F54u + (u32)i * 1u) * 2056u + 1990 /*.idx*/);
                            if (pp_ld_s8(0x80152818u + (u32)f * 952u + 931 /*.b931*/) == pp_ld_s8(0x80152818u + (u32)c * 952u + 931 /*.b931*/))
                                {
                                    pp_st_s32(0x80150B60u, pp_ld_s32(0x80150B60u) + 1);
                                    pp_st_s8(0x80150B68u + (u32)i * 1u, 1);
                                }
                        }
                }
            else
                {
                    s16 ia;
                    s16 ib;
                    s16 f;
                    s16 c;
                    for (i = 0; i < pp_ld_s16(0x8014A108u) - 1; i++)
                        {
                            for (j = 0; j < pp_ld_s16(0x8014A108u) - 1; j++)
                                {
                                    a = pp_ld_s8(0x80143F54u + (u32)j * 1u);
                                    b = pp_ld_s8(0x80143F54u + (u32)(j + 1) * 1u);
                                    ia = pp_ld_s16(0x8014A250u + (u32)a * 2056u + 1990 /*.idx*/);
                                    ib = pp_ld_s16(0x8014A250u + (u32)b * 2056u + 1990 /*.idx*/);
                                    if (pp_ld_s8(0x80152818u + (u32)ib * 952u + 238 /*.b238*/) < pp_ld_s8(0x80152818u + (u32)ia * 952u + 238 /*.b238*/))
                                        {
                                            pp_st_s8(0x80143F54u + (u32)(j + 1) * 1u, a);
                                            pp_st_s8(0x80143F54u + (u32)j * 1u, b);
                                        }
                                }
                        }
                    for (i = 1; i < pp_ld_s16(0x8014A108u); i++)
                        {
                            f = pp_ld_s16(0x8014A250u + (u32)pp_ld_s8(0x80143F54u + 0 * 1u) * 2056u + 1990 /*.idx*/);
                            c = pp_ld_s16(0x8014A250u + (u32)pp_ld_s8(0x80143F54u + (u32)i * 1u) * 2056u + 1990 /*.idx*/);
                            if (pp_ld_s8(0x80152818u + (u32)f * 952u + 238 /*.b238*/) == pp_ld_s8(0x80152818u + (u32)c * 952u + 238 /*.b238*/))
                                {
                                    pp_st_s32(0x80150B60u, pp_ld_s32(0x80150B60u) + 1);
                                    pp_st_s8(0x80150B68u + (u32)i * 1u, 1);
                                }
                        }
                }
    }
}

PPRet pp_thunk_results_sort(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_results_sort();
    return r;
}
const PPPortInfo pp_info_results_sort = { "results_sort", 0x800F7F3Cu, "", 'v', 32, pp_thunk_results_sort, 'g' };

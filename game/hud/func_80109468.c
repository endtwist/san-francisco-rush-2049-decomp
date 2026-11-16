/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_80109468
 *   ROM addr : 0x80109468   size: 1528 bytes   image: game (0x80086A50)
 *   subsystem: hud
 *   source   : SFRush2049-decomp/src/blob/func_80109468.c (byte-matched; lock src/blob/func_80109468.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_80109468.c (see docs/058). */
#include "pp_rt.h"

s32 pp_func_80109468(u32 blt);

/* NOTE: string "MAP_MD" located in dump at 0x80120E40 */

/* func_80109468 @ 0x80109468: mechanically ported by port.py */
s32 pp_func_80109468(u32 blt)
{
    {
        s32 dx;
        s32 dz;
        s32 w;
        s32 h;
        s32 offx;
        s32 offz;
        s32 i;
        s32 j;
        s32 x;
        s32 y;
        s32 px;
        s32 pz;
        s32 col;
        u32 row;
        s32 hide;
        s32 t;
        (hide = (s32)(((((s32)(pp_ld_s16(0x80151AD0u))) >= 5) || (((s32)(pp_ld_s8(0x80156BDCu))) == 0))));
        if ((hide != ((s32)(pp_ld_s8((blt + 26 /*Blit.Hide*/))))))
            {
                pp_st_s8((blt + 26 /*Blit.Hide*/), ((s8)(hide)));
                pp_call_v(0x80094EC8u, "i", "Input_ApplyPadConfig", 1, pp_ai((u32)(blt)));
            }
        if (pp_ld_s8((blt + 26 /*Blit.Hide*/)))
            {
                return 1;
            }
        if ((!((pp_ld_u32((blt + 44 /*Blit.AnimID*/)) & ((u32)(16))))))
            {
                return 1;
            }
        if ((((s32)(pp_ld_s16(0x80151AD0u))) == 4))
            {
                pp_call_v(0x800EF5B0u, "iii", "func_800EF5B0", 3, pp_ai((u32)(blt)), pp_ai((u32)(0x80120E40u)), pp_ai((u32)(0)));
            }
        pp_st_s32(0x801161C4u, ((s32)(pp_ld_s16((blt + 20 /*Blit.Width*/)))));
        if ((pp_ld_u32((blt + 44 /*Blit.AnimID*/)) & ((u32)(16))))
            {
                pp_st_u32((blt + 44 /*Blit.AnimID*/), (pp_ld_u32((blt + 44 /*Blit.AnimID*/)) & ((u32)(15))));
                pp_st_s16((blt + 14 /*Blit.X*/), ((s16)((pp_ld_s32(((0x801160A8u + (u32)((((s32)(pp_ld_s16(0x80151AD0u))) - 1)) * 8u) + 0 /*.x*/)) - pp_div_s32(pp_ld_s32(0x801161C4u), 2)))));
                pp_st_s16((blt + 16 /*Blit.Y*/), ((s16)((pp_ld_s32(((0x801160A8u + (u32)((((s32)(pp_ld_s16(0x80151AD0u))) - 1)) * 8u) + 4 /*.y*/)) - pp_div_s32(pp_ld_s32(0x801161C4u), 2)))));
                pp_call_v(0x80094EC8u, "i", "Input_ApplyPadConfig", 1, pp_ai((u32)(blt)));
            }
        (dx = (s32)((((s32)(pp_ld_s16((0x801407B4u + (u32)(0) * 2u)))) - ((s32)(pp_ld_s16((0x801407D4u + (u32)(0) * 2u)))))));
        (dz = (s32)((((s32)(pp_ld_s16((0x801407B4u + (u32)(2) * 2u)))) - ((s32)(pp_ld_s16((0x801407D4u + (u32)(2) * 2u)))))));
        if ((dz < dx))
            {
                (t = (s32)((pp_ld_s32(0x801161C4u) - 8)));
                (w = (s32)(t));
                (h = (s32)(pp_div_s32((dz * t), dx)));
            }
        else
            {
                (t = (s32)((pp_ld_s32(0x801161C4u) - 8)));
                (h = (s32)(t));
                (w = (s32)(pp_div_s32((dx * t), dz)));
            }
        (offx = (s32)((pp_div_s32((((pp_ld_s32(0x801161C4u) - w) - 8)), 2) + 4)));
        (offz = (s32)((pp_div_s32((((pp_ld_s32(0x801161C4u) - h) - 8)), 2) + 4)));
        for ((pz = (s32)(0)); (pz < pp_ld_s32(0x801161C4u)); (pz++))
            {
                for ((px = (s32)(0)); (px < pp_div_s32(pp_ld_s32(0x801161C4u), 2)); (px++))
                    {
                        pp_st_u8((pp_ld_u32((pp_ld_u32((blt + 8 /*Blit.info*/)) + 24 /*TexDef.data*/)) + (u32)((pp_div_s32((pz * pp_ld_s32(0x801161C4u)), 2) + px)) * 1u), ((u8)(0)));
                    }
            }
        for ((i = (s32)(0)); (i < ((s32)(pp_ld_u16((0x801407F0u + 0 /*PathGraph.count*/))))); (i++))
            {
                if ((i >= ((s32)(pp_ld_u16((0x801407F0u + 0 /*PathGraph.count*/))))))
                    {
                        for ((j = (s32)(0)); (j < ((s32)(pp_ld_u8((0x801407F0u + 8 /*PathGraph.numSets*/))))); (j++))
                            {
                                if ((((pp_ld_u32(0x801409E8u) + (u32)(i) * 6u) >= pp_ld_u32(((pp_ld_u32((0x801407F0u + 12 /*PathGraph.sets*/)) + (u32)(j) * 16u) + 12 /*PathSet.points*/))) && ((pp_ld_u32(0x801409E8u) + (u32)(i) * 6u) < ((u32)(pp_ld_u32(((pp_ld_u32((0x801407F0u + 12 /*PathGraph.sets*/)) + (u32)(j) * 16u) + 12 /*PathSet.points*/))) + (u32)(((s32)(pp_ld_u16(((pp_ld_u32((0x801407F0u + 12 /*PathGraph.sets*/)) + (u32)(j) * 16u) + 10 /*PathSet.count*/))))) * 6u))))
                                    {
                                        break;
                                    }
                            }
                        if ((((s32)(pp_ld_u8(((pp_ld_u32((0x801407F0u + 12 /*PathGraph.sets*/)) + (u32)(j) * 16u) + 0 /*PathSet.type*/)))) == 0))
                            {
                                (i = (s32)((s32)i + (s32)((((s32)(pp_ld_u16(((pp_ld_u32((0x801407F0u + 12 /*PathGraph.sets*/)) + (u32)(j) * 16u) + 10 /*PathSet.count*/)))) - 1))));
                                continue;
                            }
                    }
                (px = (s32)((pp_div_s32((((((s32)(pp_ld_s16((((pp_ld_u32((0x801407F0u + 4 /*PathGraph.points*/)) + (u32)(i) * 6u) + 0 /*PathPoint.pos*/) + (u32)(0) * 2u)))) - ((s32)(pp_ld_s16((0x801407D4u + (u32)(0) * 2u)))))) * w), dx) + offx)));
                (pz = (s32)((pp_div_s32((((((s32)(pp_ld_s16((((pp_ld_u32((0x801407F0u + 4 /*PathGraph.points*/)) + (u32)(i) * 6u) + 0 /*PathPoint.pos*/) + (u32)(2) * 2u)))) - ((s32)(pp_ld_s16((0x801407D4u + (u32)(2) * 2u)))))) * h), dz) + offz)));
                for ((y = (s32)((pz - 2))); (y <= (pz + 2)); (y++))
                    {
                        for ((x = (s32)((px - 2))); (x <= (px + 2)); (x++))
                            {
                                if (((((x >= 0) && (x < pp_ld_s32(0x801161C4u))) && (y >= 0)) && (y < pp_ld_s32(0x801161C4u))))
                                    {
                                        (col = (s32)(((((s32)(pp_ld_s8(0x80140A04u))) == 0) ? ((pp_ld_s32(0x801161C4u) - x) - 1) : x)));
                                        (row = (u32)(((u32)(((u32)(pp_ld_u32((pp_ld_u32((blt + 8 /*Blit.info*/)) + 24 /*TexDef.data*/))) + (u32)(pp_div_s32(((((pp_ld_s32(0x801161C4u) - y) - 1)) * pp_ld_s32(0x801161C4u)), 2)) * 1u)) + (u32)(pp_div_s32(col, 2)) * 1u)));
                                        if (((((x <= (px - 2)) || (x >= (px + 2))) || (y <= (pz - 2))) || (y >= (pz + 2))))
                                            {
                                                if ((col & 1))
                                                    {
                                                        if ((((((s32)(pp_ld_u8(row))) & 15)) != 14))
                                                            {
                                                                pp_st_u8(row, ((u8)((((((s32)(pp_ld_u8(row))) & 240)) | 13))));
                                                            }
                                                    }
                                                else
                                                    {
                                                        if ((((((s32)(pp_ld_u8(row))) & 240)) != 224))
                                                            {
                                                                pp_st_u8(row, ((u8)((((((s32)(pp_ld_u8(row))) & 15)) | 208))));
                                                            }
                                                    }
                                            }
                                        else
                                            if ((col & 1))
                                                {
                                                    pp_st_u8(row, ((u8)((((((s32)(pp_ld_u8(row))) & 240)) | 14))));
                                                }
                                            else
                                                {
                                                    pp_st_u8(row, ((u8)((((((s32)(pp_ld_u8(row))) & 15)) | 224))));
                                                }
                                    }
                            }
                    }
            }
        return 1;
    }
}

PPRet pp_thunk_func_80109468(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_func_80109468((u32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_80109468 = { "func_80109468", 0x80109468u, "i", 'i', 32, pp_thunk_func_80109468, 'g' };

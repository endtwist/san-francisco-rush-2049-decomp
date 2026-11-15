/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : sfx_position_3d
 *   ROM addr : 0x800B2928   size: 692 bytes   image: game (0x80086A50)
 *   subsystem: audio
 *   source   : SFRush2049-decomp/src/blob/sfx_position_3d.c (byte-matched; lock src/blob/sfx_position_3d.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/sfx_position_3d.c (see docs/058). */
#include "pp_rt.h"

void pp_sfx_position_3d(s32 for_game);

/* sfx_position_3d @ 0x800B2928: mechanically ported by port.py */
void pp_sfx_position_3d(s32 for_game)
{
    PP_FRAME(_fp, 24);
    {
        s32 i;
        s32 j;
        s32 k;
        s32 model;
        for ((i = (s32)(0)); (i < 32); (i++))
            {
                pp_st_u32((0x8013F300u + (u32)(i) * 4u), ((u32)((((s32)(((u16)(((((((((((s32)(pp_ld_u8(((0x801226C0u + (u32)(i) * 4u) + 0 /*Rgb.r*/)))) << 8)) & 63488)) | ((((((s32)(pp_ld_u8(((0x801226C0u + (u32)(i) * 4u) + 1 /*Rgb.g*/)))) << 3)) & 1984))) | ((((((s32)(pp_ld_u8(((0x801226C0u + (u32)(i) * 4u) + 2 /*Rgb.b*/)))) >> 2)) & 62))) | (((0) & 1)))))))) | 1))));
            }
        pp_st_u8((0x80138664u + 0 /*Four.a*/), ((u8)(11)));
        pp_st_u8((0x80138664u + 1 /*Four.b*/), ((u8)(5)));
        pp_st_u8((0x80138664u + 2 /*Four.c*/), ((u8)(26)));
        pp_st_u8((0x80138664u + 3 /*Four.d*/), ((u8)(16)));
        if ((!for_game))
            {
                return;
            }
        pp_call_i(0x80002790u, "iii", "memset", 3, pp_ai((u32)(((u32)(0x80139320u)))), pp_ai((u32)(0)), pp_ai((u32)(((u32)(3328)))));
        if ((pp_ld_u32(0x801174B4u) & ((u32)(256))))
            {
                pp_call_v(0x80391470u, "", "func_80391470", 0);
                for ((j = (s32)(0)); (j < 156); (j++))
                    {
                        pp_st_s16((0x801427C0u + (u32)(j) * 2u), ((s16)(0)));
                    }
            }
        else
            {
                for ((i = (s32)(0)); (i < 13); (i++))
                    {
                        pp_call_v(0x800B2828u, "iii", "sfx_volume_set", 3, pp_ai((u32)(((s16)(i)))), pp_ai((u32)(((s16)(pp_ld_u8(((0x80153E88u + (u32)(i) * 8u) + 1 /*CarInfo.car*/)))))), pp_ai((u32)(pp_ld_s16((0x80142B08u + (u32)(i) * 2u)))));
                        pp_st_u8((0x8013FE90u + (u32)(i) * 1u), ((u8)(0)));
                    }
            }
        for ((k = (s32)(0)); (k < 24); (k++))
            {
                if (pp_call_i(0x800B24ECu, "iiiii", "func_800B24EC", 5, pp_ai((u32)(pp_ld_u32((0x8011B3A0u + (u32)(k) * 4u)))), pp_ai((u32)(((u32)((_fp + 0))))), pp_ai((u32)(((s8)(0)))), pp_ai((u32)(((s8)((((s32)(pp_ld_u8(0x80140BDCu))) - 1))))), pp_ai((u32)(0))))
                    {
                        pp_st_u32((0x80143F68u + (u32)(k) * 4u), (pp_ld_u32(((0x80151AE8u + (u32)((((s32)(pp_ld_u16((_fp + 0)))) >> 10)) * 8u) + 0 /*TexTable.defs*/)) + (u32)((((s32)(pp_ld_u16((_fp + 0)))) & 1023)) * 36u));
                    }
                else
                    {
                        pp_st_u32((0x80143F68u + (u32)(k) * 4u), ((u32)(0)));
                    }
            }
        for ((k = (s32)(156)); (k != 157); (k++))
            {
                pp_st_s16((0x801427C0u + (u32)(k) * 2u), ((s16)pp_call_i(0x80092E2Cu, "iiii", "string_copy_format", 4, pp_ai((u32)(pp_ld_u32((0x8011B400u + (u32)((k - 156)) * 4u)))), pp_ai((u32)(((s8)(0)))), pp_ai((u32)(((s8)((((s32)(pp_ld_u8(0x80140BDCu))) - 1))))), pp_ai((u32)(1)))));
            }
        for ((k = (s32)(0)); (k < 10); (k++))
            {
                pp_call_i(0x800B24ECu, "iiiii", "func_800B24EC", 5, pp_ai((u32)(pp_ld_u32((0x8011B404u + (u32)(k) * 4u)))), pp_ai((u32)((0x80161368u + (u32)(k) * 2u))), pp_ai((u32)(((s8)(0)))), pp_ai((u32)(((s8)((((s32)(pp_ld_u8(0x80140BDCu))) - 1))))), pp_ai((u32)(0)));
            }
    }
}

PPRet pp_thunk_sfx_position_3d(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_sfx_position_3d((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_sfx_position_3d = { "sfx_position_3d", 0x800B2928u, "i", 'v', 32, pp_thunk_sfx_position_3d, 'g' };

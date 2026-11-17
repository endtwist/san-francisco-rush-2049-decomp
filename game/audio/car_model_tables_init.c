/*
 * car_model_tables_init — initialises the car model tables (the name does not match).
 *
 * Despite the name nothing here positions a sound. The function:
 *   - builds the 32-entry RGBA5551 colour table at 0x8013F300 from the RGB bytes
 *     at 0x801226C0 (alpha bit set) and stores the four bytes 11, 5, 26, 16 at
 *     0x80138664;
 *   - with for_game == 0 stops there; otherwise clears the 3328-byte car model
 *     table at 0x80139320 (4 cars x 13 parts x 64 bytes);
 *   - if debug_flags (0x801174B4) has bit 0x100 set, calls
 *     fe_car_models_reset and zeroes the 156 s16 texture ids at 0x801427C0;
 *     otherwise calls car_model_ids_lookup for each of the 13 slots (car taken from
 *     the slot table at 0x80153E88) and clears the 13 bytes at 0x8013FE90;
 *   - looks up 24 texture names (table 0x8011B3A0) in the resource banks and
 *     stores the texture definition pointers at 0x80143F68 (0 if not found), and
 *     resolves the names of tables 0x8011B400 and 0x8011B404 into the s16 ids at
 *     0x801427C0 + 156 * 2 and 0x80161368.
 *
 * ROM: 0x800B2928 (692 bytes)
 */
#include "pp_rt.h"

void pp_car_model_tables_init(s32 for_game);

void pp_car_model_tables_init(s32 for_game)
{
    PP_FRAME(_fp, 24);
    {
        s32 i;
        s32 j;
        s32 k;
        s32 model;
        for (i = 0; i < 32; i++)
            {
                pp_st_u32(0x8013F300u + (u32)i * 4u, (u32)((u16)(((pp_ld_u8(0x801226C0u + (u32)i * 4u + 0 /*Rgb.r*/) << 8) & 63488) | ((pp_ld_u8(0x801226C0u + (u32)i * 4u + 1 /*Rgb.g*/) << 3) & 1984) | ((pp_ld_u8(0x801226C0u + (u32)i * 4u + 2 /*Rgb.b*/) >> 2) & 62) | (0 & 1)) | 1));
            }
        pp_st_u8(0x80138664u + 0 /*Four.a*/, 11);
        pp_st_u8(0x80138664u + 1 /*Four.b*/, 5);
        pp_st_u8(0x80138664u + 2 /*Four.c*/, 26);
        pp_st_u8(0x80138664u + 3 /*Four.d*/, 16);
        if (!for_game)
            {
                return;
            }
        pp_call_i(0x80002790u, "iii", "memset", 3, pp_ai(0x80139320u), pp_ai(0), pp_ai(3328));
        if (pp_ld_u32(0x801174B4u) & 256)
            {
                pp_call_v(0x80391470u, "", "fe_car_models_reset", 0);
                for (j = 0; j < 156; j++)
                    {
                        pp_st_s16(0x801427C0u + (u32)j * 2u, 0);
                    }
            }
        else
            {
                for (i = 0; i < 13; i++)
                    {
                        pp_call_v(0x800B2828u, "iii", "car_model_ids_lookup", 3, pp_ai((u32)(s16)i), pp_ai((u32)(s16)pp_ld_u8(0x80153E88u + (u32)i * 8u + 1 /*CarInfo.car*/)), pp_ai((u32)pp_ld_s16(0x80142B08u + (u32)i * 2u)));
                        pp_st_u8(0x8013FE90u + (u32)i * 1u, 0);
                    }
            }
        for (k = 0; k < 24; k++)
            {
                if (pp_call_i(0x800B24ECu, "iiiii", "MBOX_FindTexture_Err", 5, pp_ai(pp_ld_u32(0x8011B3A0u + (u32)k * 4u)), pp_ai(_fp + 0), pp_ai(0), pp_ai((u32)(s8)(pp_ld_u8(0x80140BDCu) - 1)), pp_ai(0)))
                    {
                        pp_st_u32(0x80143F68u + (u32)k * 4u, pp_ld_u32(0x80151AE8u + (u32)(pp_ld_u16(_fp + 0) >> 10) * 8u + 0 /*TexTable.defs*/) + (u32)(pp_ld_u16(_fp + 0) & 1023) * 36u);
                    }
                else
                    {
                        pp_st_u32(0x80143F68u + (u32)k * 4u, 0);
                    }
            }
        for (k = 156; k != 157; k++)
            {
                pp_st_s16(0x801427C0u + (u32)k * 2u, (s16)pp_call_i(0x80092E2Cu, "iiii", "res_record_find_by_name", 4, pp_ai(pp_ld_u32(0x8011B400u + (u32)(k - 156) * 4u)), pp_ai(0), pp_ai((u32)(s8)(pp_ld_u8(0x80140BDCu) - 1)), pp_ai(1)));
            }
        for (k = 0; k < 10; k++)
            {
                pp_call_i(0x800B24ECu, "iiiii", "MBOX_FindTexture_Err", 5, pp_ai(pp_ld_u32(0x8011B404u + (u32)k * 4u)), pp_ai(0x80161368u + (u32)k * 2u), pp_ai(0), pp_ai((u32)(s8)(pp_ld_u8(0x80140BDCu) - 1)), pp_ai(0));
            }
    }
}

PPRet pp_thunk_car_model_tables_init(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_car_model_tables_init((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_car_model_tables_init = { "car_model_tables_init", 0x800B2928u, "i", 'v', 32, pp_thunk_car_model_tables_init, 'g' };

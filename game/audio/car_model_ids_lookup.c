/*
 * car_model_ids_lookup — looks up the three texture ids of a car slot (the name does
 * not match).
 *
 * Despite the name nothing here sets a volume. For j = 0..2 it formats
 * "<car name><suffix j>" with sprintf (format string at 0x801233B8, car name
 * from the table at 0x80110D3C[car], suffix from 0x8011B42C[j]) and looks the
 * result up in resource bank `model` with res_record_find_by_name. The resulting s16
 * is stored at 0x801427C0 + (slot * 3 + j) * 2.
 *
 * ROM: 0x800B2828 (256 bytes)
 */
#include "pp_rt.h"

void pp_car_model_ids_lookup(s16 slot, s16 car, s8 model);

void pp_car_model_ids_lookup(s16 slot, s16 car, s8 model)
{
    PP_FRAME(_fp, 24);
    {
        s32 i;
        s32 j;
        s32 k;
        k = slot * 3;
        for (j = 0; j < 3; ++j, ++k)
            {
                (s32)pp_call_i(0x80004990u, "iiii", "sprintf", 4, pp_ai(_fp + 0), pp_ai(0x801233B8u), pp_ai(pp_ld_u32(0x80110D3Cu + (u32)car * 4u)), pp_ai(pp_ld_u32(0x8011B42Cu + (u32)j * 4u)));
                pp_st_u16(0x801427C0u + (u32)k * 2u, (u16)pp_call_i(0x80092E2Cu, "iiii", "res_record_find_by_name", 4, pp_ai(_fp + 0), pp_ai((u32)(s8)(s32)model), pp_ai((u32)(s8)(s32)model), pp_ai(1)));
            }
    }
}

PPRet pp_thunk_car_model_ids_lookup(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_car_model_ids_lookup((s16)a[0].v.i, (s16)a[1].v.i, (s8)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_car_model_ids_lookup = { "car_model_ids_lookup", 0x800B2828u, "iii", 'v', 32, pp_thunk_car_model_ids_lookup, 'g' };

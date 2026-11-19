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
#include "native/types.h"
#include "native/nat.h"
#include "nat_frame.h"
#include <assert.h>
#include "rom_calls.h"

void pp_car_model_ids_lookup(s16 slot, s16 car, s8 model);

/* Looks up the three texture ids of a car slot: "<car name><suffix j>" in the bank `model` for each of three suffixes, stored at
 * texframes[slot * 3 + j]. The name table and the suffix table hold the addresses of their strings. */
void pp_car_model_ids_lookup(s16 slot, s16 car, s8 model)
{
    s32 j;
    s32 k;
    assert(car >= 0 && car < (s32)(sizeof arr_80110D3C / sizeof arr_80110D3C[0]));
    assert(slot >= 0 && slot * 3 + 2 < (s32)(sizeof texframes / sizeof texframes[0]));
    k = slot * 3;
    for (j = 0; j < 3; ++j, ++k) {
        pp_call_i(0x80004990u, "iiii", "sprintf", 4, pp_ai(NAT_FRAME_BUF()), pp_ai(nat_map_n64(&unk_80123364[84])),
                  pp_ai(arr_80110D3C[car]), pp_ai(arr_8011B42C[j]));
        texframes[k].tex_id_0 = (u16)res_record_find_by_name(NAT_FRAME_BUF(), (s8)(s32)model, (s8)(s32)model, 1);
    }
}

PPRet pp_thunk_car_model_ids_lookup(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_car_model_ids_lookup((s16)a[0].v.i, (s16)a[1].v.i, (s8)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_car_model_ids_lookup = { "car_model_ids_lookup", 0x800B2828u, "iii", 'v', 32, pp_thunk_car_model_ids_lookup, 'g' };

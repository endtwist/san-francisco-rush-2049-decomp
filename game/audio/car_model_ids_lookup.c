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
#include "native/nat_buf.h"
#include "native/nat_bounds.h"
#include "native/nat_host.h"

/* the names of the car texture sets of the data segment (the table the original indexes by car) and the three suffixes of a car slot's
 * texture ids; the lookup formats "<car name><suffix>" */
static const char *const car_names[13] = {
    "CAR1", "CAR2", "CAR3", "CAR4", "CAR5", "CAR6", "CAR7", "CAR8", "CAR9", "CAR10", "CAR11", "CAR12", "CAR13",
};
static const char *const model_suffixes[3] = { "FRAME1", "HOOD", "SHEEN" };

void pp_car_model_ids_lookup(s16 slot, s16 car, s8 model);
s32 pp_res_record_find_by_name(const u8 *name, s8 first, s8 last, s8 complain);   /* frontend/res_record_find_by_name.c */

/* Looks up the three texture ids of a car slot: "<car name><suffix j>" in the bank `model` for each of three suffixes, stored at
 * texframes[slot * 3 + j]. The name is built in a local buffer that the record lookup reads through its pointer. */
void pp_car_model_ids_lookup(s16 slot, s16 car, s8 model)
{
    u8 name[64];
    s32 j;
    s32 k;
    const char *car_name = NAT_AT(car_names, car);

    memset(name, 0, sizeof name);
    k = slot * 3;
    for (j = 0; j < 3; ++j, ++k) {
        nat_sprintf((char *)name, "%s%s", car_name, model_suffixes[j]);
        NAT_AT(texframes, k).tex_id_0 = (u16)pp_res_record_find_by_name(name, model, model, 1);
    }
}

PPRet pp_thunk_car_model_ids_lookup(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_car_model_ids_lookup((s16)a[0].v.i, (s16)a[1].v.i, (s8)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_car_model_ids_lookup = { "car_model_ids_lookup", 0x800B2828u, "iii", 'v', 32, pp_thunk_car_model_ids_lookup, 'g' };

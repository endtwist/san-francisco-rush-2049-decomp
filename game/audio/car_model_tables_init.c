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
#include "native/types.h"
#include "native/nat.h"
#include "nat_frame.h"
#include <assert.h>
#include "rom_calls.h"

void pp_car_model_tables_init(s32 for_game);

/* Native: the texture lookups (MBOX_FindTexture_Err, res_record_find_by_name, car_model_ids_lookup) and the overlay reset are
 * calls to functions that are not converted yet; the id MBOX_FindTexture_Err returns for the 24 textures goes through the frame
 * slot of the unconverted port (24 bytes, slot 0, a halfword). The texture definition of a hit is the 36-byte record of its bank
 * table (bank data outside the native model): its pointer is an address token. */
void pp_car_model_tables_init(s32 for_game)
{
    s32 i;
    s32 k;
    u32 id;
    u32 *slot;
    assert(sizeof car_part_slots / sizeof car_part_slots[0] >= 52);
    for (i = 0; i < 32; i++) {
        arr_8013F300[i] = (u32)((u16)(((arr_801226C0[i].r << 8) & 63488) | ((arr_801226C0[i].g << 3) & 1984) |
                                      ((arr_801226C0[i].unk_2 >> 2) & 62) | (0 & 1)) | 1);
    }
    rgb_four[0] = 11;
    rgb_four[1] = 5;
    rgb_four[2] = 26;
    rgb_four[3] = 16;
    if (!for_game)
        return;
    rom_memset(nat_map_n64(car_part_slots), 0, 3328);
    if (gstate & 256) {
        pp_call_v(0x80391470u, "", "fe_car_models_reset", 0);   /* the frontend overlay: a direct call once overlays are gone */
        for (i = 0; i < 156; i++)
            texframes[i].tex_id_0 = 0;
    } else {
        for (i = 0; i < 13; i++) {
            car_model_ids_lookup((s16)i, (s16)slots[i].model, car_model_slot[i]);
            arr_8013FE90[i] = 0;
        }
    }
    slot = NAT_FRAME_SLOT(24, 0);
    for (k = 0; k < 24; k++) {
        if (MBOX_FindTexture_Err(arr_8011B3A0[k], nat_map_n64(slot), 0, (s8)(lang.unk_0_0 - 1), 0)) {
            id = *slot >> 16;
            assert((id >> 10) < sizeof arr_80151AE8 / sizeof arr_80151AE8[0]);
            texdef_ref[k].def = nat_map_host(nat_map_n64(arr_80151AE8[id >> 10].first) + (id & 1023) * 36u);
        } else {
            texdef_ref[k].def = NULL;
        }
    }
    texframes[156].tex_id_0 = (u16)(s16)res_record_find_by_name(arr_8011B3A0[24], 0, (s8)(lang.unk_0_0 - 1), 1);
    for (k = 0; k < 10; k++)
        MBOX_FindTexture_Err(arr_8011B404[k], nat_map_n64(&arr_80161368[k]), 0, (s8)(lang.unk_0_0 - 1), 0);
}

PPRet pp_thunk_car_model_tables_init(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_car_model_tables_init((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_car_model_tables_init = { "car_model_tables_init", 0x800B2928u, "i", 'v', 32, pp_thunk_car_model_tables_init, 'g' };

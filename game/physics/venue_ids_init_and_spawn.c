/*
 * venue_ids_init_and_spawn — looks up the venue object ids by name and spawns the venue placements.
 *
 * Fills the id table texframes[157..385] (halfwords) with the resource record found for each name of four string tables (59 names from
 * 0x8011B02C, 8 from 0x8011AFDC, 12 from 0x8011AFFC, and 150 from 0x8011B118), with one more entry ("MINEG1") between the
 * third and the fourth when the cone-mines or car-mines cheat is on, then spawns the venue placements.
 *
 * Native: the id table is texframes[386] and the four name tables are runs of arr_8011AF90 (the words are the N64 addresses of ROM strings,
 * the model has no string objects for the data section: res_record_find_by_name keeps going through the registry with the word, as
 * car_model_tables_init does with its name tables); the "MINEG1" literal is the string (the replayed call carries its address 0x8012325C).
 * venue_placements_spawn is not converted yet and stays a registry call.
 *
 * ROM: 0x800B338C (180 bytes)
 */
#include "pp_rt.h"
#include "native/nat_idx.h"
#include "native/nat_stage.h"
#include "native/types.h"
#include "native/nat.h"
#include "rom_calls.h"
#undef venue_ids_init_and_spawn   /* rom_calls.h names the callers' macro; this file defines the function */

void venue_ids_init_and_spawn(void);
s32 pp_res_record_find_by_name(const u8 *name, s8 first, s8 last, s8 complain);

/* the word k of the name tables that start at N64 address `table` (inside arr_8011AF90, 0x8011AF90 + 4 * word) */
static u32 name_word(u32 table, s32 k)
{
    return arr_8011AF90[NAT_IDX((s32)((table - 0x8011AF90u) / 4u) + k, 248)];
}

/* venue_ids_init_and_spawn @ 0x800B338C */
void venue_ids_init_and_spawn(void)
{
    s32 i;

    for (i = 157; i < 216; i++)
        texframes[NAT_IDX(i, 386)].tex_id_0 = (u16)res_record_find_by_name(name_word(0x8011B02Cu, i - 157), 0, (s8)(lang.unk_0_0 - 1), 0);
    for (; i < 224; i++)
        texframes[NAT_IDX(i, 386)].tex_id_0 = (u16)res_record_find_by_name(name_word(0x8011AFDCu, i - 216), 0, (s8)(lang.unk_0_0 - 1), 0);
    for (; i < 236; i++)
        texframes[NAT_IDX(i, 386)].tex_id_0 = (u16)res_record_find_by_name(name_word(0x8011AFFCu, i - 224), 0, (s8)(lang.unk_0_0 - 1), 0);
    if (cheats_8013FECC.cone_mines || cheats_8013FECC.car_mines) {
        s32 id;

        NAT_CALL(id = res_record_find_by_name(0x8012325Cu, 0, (s8)(lang.unk_0_0 - 1), 0),
                 id = pp_res_record_find_by_name((const u8 *)"MINEG1", 0, (s8)(lang.unk_0_0 - 1), 0));
        texframes[NAT_IDX(i, 386)].tex_id_0 = (u16)id;
        i++;
    }
    for (; i < 386; i++)
        texframes[i].tex_id_0 = (u16)res_record_find_by_name(name_word(0x8011B118u, i - 236), 0, (s8)(lang.unk_0_0 - 1), 0);
    venue_placements_spawn();
}

PPRet pp_thunk_venue_ids_init_and_spawn(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    venue_ids_init_and_spawn();
    return r;
}
const PPPortInfo pp_info_venue_ids_init_and_spawn = { "venue_ids_init_and_spawn", 0x800B338Cu, "", 'v', 32, pp_thunk_venue_ids_init_and_spawn, 'g' };

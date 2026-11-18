/*
 * venue_ids_init_and_spawn — fills a table of 16-bit ids from string-pointer tables, then updates engine sound.
 *
 * Entries 157..385 of the u16 table at 0x801427C0 are each set to the low 16
 * bits of 0x80092E2C(name, 0, byte 0x80140BDC - 1, 0), taking the names from
 * the pointer tables at 0x8011B02C (59), 0x8011AFDC (8), 0x8011AFFC (12),
 * 0x8011B118 (150); one more name (0x8012325C) is added after the third table
 * when 0x8013FECC or 0x8013FECD is set. It ends by calling the engine sound
 * update at 0x800B2DF8. Despite the name it has no tire sounds of its own.
 *
 * ROM: 0x800B338C (504 bytes)
 */
#include "pp_rt.h"
#include "state.h"
#include "rom_calls.h"

void pp_venue_ids_init_and_spawn(void);

/* NOTE: string "MINEG1": 2 copies in the image; the retail code of venue_ids_init_and_spawn addresses 0x8012325C */

/* venue_ids_init_and_spawn @ 0x800B338C */
void pp_venue_ids_init_and_spawn(void)
{
    {
        s32 i;
        for (i = 157; i < 216; i++)
            {
                pp_st_u16(0x801427C0u + (u32)i * 2u, (u16)res_record_find_by_name(pp_ld_u32(0x8011B02Cu + (u32)(i - 157) * 4u), 0, (s8)(pp_ld_u8(0x80140BDCu) - 1), 0));
            }
        for (; i < 224; i++)
            {
                pp_st_u16(0x801427C0u + (u32)i * 2u, (u16)res_record_find_by_name(pp_ld_u32(0x8011AFDCu + (u32)(i - 216) * 4u), 0, (s8)(pp_ld_u8(0x80140BDCu) - 1), 0));
            }
        for (; i < 236; i++)
            {
                pp_st_u16(0x801427C0u + (u32)i * 2u, (u16)res_record_find_by_name(pp_ld_u32(0x8011AFFCu + (u32)(i - 224) * 4u), 0, (s8)(pp_ld_u8(0x80140BDCu) - 1), 0));
            }
        if (LD(g_cheats.cone_mines) || LD(g_cheats.car_mines))
            {
                pp_st_u16(0x801427C0u + (u32)i * 2u, (u16)res_record_find_by_name(0x8012325Cu, 0, (s8)(pp_ld_u8(0x80140BDCu) - 1), 0));
                i++;
            }
        for (; i < 386; i++)
            {
                pp_st_u16(0x801427C0u + (u32)i * 2u, (u16)res_record_find_by_name(pp_ld_u32(0x8011B118u + (u32)(i - 236) * 4u), 0, (s8)(pp_ld_u8(0x80140BDCu) - 1), 0));
            }
        venue_placements_spawn();
    }
}

PPRet pp_thunk_venue_ids_init_and_spawn(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_venue_ids_init_and_spawn();
    return r;
}
const PPPortInfo pp_info_venue_ids_init_and_spawn = { "venue_ids_init_and_spawn", 0x800B338Cu, "", 'v', 32, pp_thunk_venue_ids_init_and_spawn, 'g' };

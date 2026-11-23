/*
 * venue_ids_init_and_spawn — looks up the venue object ids by name and spawns the venue placements.
 *
 * Fills the id table texframes[157..385] (halfwords) with the resource record found for each name of four string tables (59 names of
 * the scene table, 8 of the props, 12 of the signs and 150 of the track table), with one more entry ("MINEG1") between the
 * third and the fourth when the cone-mines or car-mines cheat is on, then spawns the venue placements.
 *
 * Native: the id table is texframes[386] and the four name tables are runs of venue_ptr_table (the words are the N64 addresses of ROM strings,
 * the model has no string objects for the data section: name_string turns the word into the host pointer of the string, as the other
 * name tables of the program do); the "MINEG1" literal is the string. res_record_find_by_name and venue_placements_spawn are the typed
 * native functions.
 *
 * ROM: 0x800B338C (180 bytes)
 *
 * dc-direct: 0x80092E2C=game/frontend/res_record_find_by_name.c, 0x800B2DF8=game/audio/venue_placements_spawn.c
 */
#include "pp_rt.h"
#include "native/nat_idx.h"
#include "native/nat_stage.h"
#include "native/types.h"
#include "native/nat.h"
#include "rom_calls.h"
void pp_venue_placements_spawn(void);   /* audio/venue_placements_spawn.c */
#undef venue_ids_init_and_spawn   /* rom_calls.h names the callers' macro; this file defines the function */

void venue_ids_init_and_spawn(void);
s32 pp_res_record_find_by_name(const u8 *name, s8 first, s8 last, s8 complain);

void pp_venue_placements_spawn(void);   /* audio/venue_placements_spawn.c */

/* the first word of each of the four name tables inside venue_ptr_table */
enum { NAMES_SCENE = 39, NAMES_PROPS = 19, NAMES_SIGNS = 27, NAMES_TRACK = 98 };

/* the name k of the table that starts at word `first` of venue_ptr_table (an index into the array, not an address) */
static const u8 *name_string(s32 first, s32 k)
{
    return (const u8 *)nat_map_host(venue_ptr_table[NAT_IDX(first + k, 248)]);
}

/* venue_ids_init_and_spawn @ 0x800B338C */
void venue_ids_init_and_spawn(void)
{
    s32 i;

    for (i = 157; i < 216; i++)
        texframes[NAT_IDX(i, 386)].res_id = (u16)pp_res_record_find_by_name(name_string(NAMES_SCENE, i - 157), 0, (s8)(lang.language - 1), 0);
    for (; i < 224; i++)
        texframes[NAT_IDX(i, 386)].res_id = (u16)pp_res_record_find_by_name(name_string(NAMES_PROPS, i - 216), 0, (s8)(lang.language - 1), 0);
    for (; i < 236; i++)
        texframes[NAT_IDX(i, 386)].res_id = (u16)pp_res_record_find_by_name(name_string(NAMES_SIGNS, i - 224), 0, (s8)(lang.language - 1), 0);
    if (cheat_mines_abort.cone_mines || cheat_mines_abort.car_mines) {
        s32 id;

        id = pp_res_record_find_by_name((const u8 *)"MINEG1", 0, (s8)(lang.language - 1), 0);
        texframes[NAT_IDX(i, 386)].res_id = (u16)id;
        i++;
    }
    for (; i < 386; i++)
        texframes[i].res_id = (u16)pp_res_record_find_by_name(name_string(NAMES_TRACK, i - 236), 0, (s8)(lang.language - 1), 0);
    pp_venue_placements_spawn();
}

PPRet pp_thunk_venue_ids_init_and_spawn(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    venue_ids_init_and_spawn();
    return r;
}
const PPPortInfo pp_info_venue_ids_init_and_spawn = { "venue_ids_init_and_spawn", 0x800B338Cu, "", 'v', 32, pp_thunk_venue_ids_init_and_spawn, 'g' };

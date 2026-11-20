/*
 * records_tables_clear — zeroes the global records tables.
 *
 * Clears five RAM tables with memset: 1152 bytes at 0x80150F88 (the per-track
 * best times, 12 x 96), 256 bytes at 0x80151410, 96 bytes at 0x80151578, 24 bytes
 * at 0x801515F8 and 112 bytes at 0x80151618.
 *
 * ROM: 0x800C9404 (124 bytes)
 *
 * Native: each table is cleared as a whole by the memset of the libc shim, from the address of the model's block that starts it
 * (round 3, U4: the stunt, battle, obstacle and circuit statistics are whole records tables of the model, stunt_stats, battle_stats,
 * obstacle_stats and circuit_stats; the best-time table arr_80150F88 is whole already).
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "rom_calls.h"

#undef records_tables_clear   /* rom_calls.h names every ROM function as a call macro; this file defines it */

void records_tables_clear(void);

/* records_tables_clear @ 0x800C9404 */
void records_tables_clear(void)
{
    rom_memset(nat_map_n64(&arr_80150F88[0]), 0, 1152u);
    rom_memset(nat_map_n64(&stunt_stats[0]), 0, 256u);
    rom_memset(nat_map_n64(&battle_stats[0]), 0, 96u);
    rom_memset(nat_map_n64(&obstacle_stats), 0, 24u);
    rom_memset(nat_map_n64(&circuit_stats[0]), 0, 112u);
}

PPRet pp_thunk_records_tables_clear(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    records_tables_clear();
    return r;
}
const PPPortInfo pp_info_records_tables_clear = { "records_tables_clear", 0x800C9404u, "", 'v', 32, pp_thunk_records_tables_clear, 'g' };

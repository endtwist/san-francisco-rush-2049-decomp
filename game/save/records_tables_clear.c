/*
 * records_tables_clear — zeroes the global records tables.
 *
 * Clears five RAM tables with memset: 1152 bytes at 0x80150F88 (the per-track
 * best times, 12 x 96), 256 bytes at 0x80151410, 96 bytes at 0x80151578, 24 bytes
 * at 0x801515F8 and 112 bytes at 0x80151618.
 *
 * ROM: 0x800C9404 (124 bytes)
 *
 * Native: each table is cleared as a whole from the model's blocks: the best-time rows (rank_weights and the halfwords arr_80150F88 holds
 * of the same rows), stunt_stats (and the halfwords of arr_80151410), battle_stats, obstacle_stats and circuit_stats.
 */
#include "pp_rt.h"
#include <string.h>
#include "native/types.h"
#include "native/nat.h"

void records_tables_clear(void);

/* records_tables_clear @ 0x800C9404 */
void records_tables_clear(void)
{
    memset(rank_weights, 0, sizeof rank_weights);
    memset(arr_80150F88, 0, sizeof arr_80150F88);
    memset(stunt_stats, 0, sizeof stunt_stats);
    memset(arr_80151410, 0, sizeof arr_80151410);
    memset(battle_stats, 0, sizeof battle_stats);
    memset(&obstacle_stats, 0, sizeof obstacle_stats);
    memset(circuit_stats, 0, sizeof circuit_stats);
}

PPRet pp_thunk_records_tables_clear(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    records_tables_clear();
    return r;
}
const PPPortInfo pp_info_records_tables_clear = { "records_tables_clear", 0x800C9404u, "", 'v', 32, pp_thunk_records_tables_clear, 'g' };

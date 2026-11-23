/*
 * records_tables_clear — zeroes the global records tables.
 *
 * Clears the best-time rows (rank_weights), the stunt statistics, the battle statistics, the obstacle statistics and the circuit
 * statistics.
 *
 * ROM: 0x800C9404 (124 bytes)
 */
#include <string.h>
#include "native/types.h"

void records_tables_clear(void);

void records_tables_clear(void)
{
    memset(rank_weights, 0, sizeof rank_weights);
    memset(stunt_stats, 0, sizeof stunt_stats);
    memset(battle_stats, 0, sizeof battle_stats);
    memset(&obstacle_stats, 0, sizeof obstacle_stats);
    memset(circuit_stats, 0, sizeof circuit_stats);
}

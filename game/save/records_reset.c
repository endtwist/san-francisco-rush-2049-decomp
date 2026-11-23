/*
 * records_reset — clears the global records.
 *
 * Calls records_tables_clear, fills the record owner table rank_ids (12 tracks x 15 entries) with the none value, then clears
 * name_table and name_table_ages.
 *
 * ROM: 0x800C9480 (168 bytes)
 */
#include <string.h>
#include "native/types.h"
#include "native/rank_id.h"

void records_tables_clear(void);
void records_reset(void);

void records_reset(void)
{
    s32 i;
    s32 k;
    records_tables_clear();
    for (i = 0; i < 12; i++)
        for (k = 0; k < 15; k++)
            rank_ids[i].id[k] = rank_id_none();
    memset(name_table, 0, sizeof name_table);
    memset(name_table_ages, 0, sizeof name_table_ages);
}

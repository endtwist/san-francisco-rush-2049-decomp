/*
 * records_reset — clears the global records.
 *
 * Calls records_tables_clear, fills the record owner table at 0x80151690 (12
 * tracks x 3 classes x 5 entries) with -1, then clears the 260-byte name table
 * at 0x80151968 and the 40 bytes at 0x80151A78.
 *
 * ROM: 0x800C9480 (168 bytes)
 *
 * Native: the owner table is rank_ids (12 tracks x 15 entries), the two name tables are name_table and arr_80151A78.
 */
#include "pp_rt.h"
#include <string.h>
#include "native/types.h"

void records_tables_clear(void);
void records_reset(void);

/* records_reset @ 0x800C9480 */
void records_reset(void)
{
    s32 i;
    s32 k;
    records_tables_clear();
    for (i = 0; i < 12; i++)
        for (k = 0; k < 15; k++)
            rank_ids[i].id[k] = -1;
    memset(name_table, 0, sizeof name_table);
    memset(arr_80151A78, 0, sizeof arr_80151A78);
}

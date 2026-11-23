/*
 * records_reset — clears the global records.
 *
 * Calls records_tables_clear, fills the record owner table at 0x80151690 (12
 * tracks x 3 classes x 5 entries) with -1, then clears the 260-byte name table
 * at 0x80151968 and the 40 bytes at 0x80151A78.
 *
 * ROM: 0x800C9480 (168 bytes)
 *
 * Native: the owner table is rank_ids (12 tracks x 15 entries), the two name tables are name_table and name_table_ages.
 */
#include "pp_rt.h"
#include <string.h>
#include "native/types.h"
#include "native/nat.h"
#include "native/rank_id.h"
#include "save/records_rows.h"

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
            rank_ids[i].id[k] = rank_id_none();
    memset(name_table, 0, sizeof name_table);
    memset(name_table_ages, 0, sizeof name_table_ages);
}

PPRet pp_thunk_records_reset(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    records_reset();
    return r;
}
const PPPortInfo pp_info_records_reset = { "records_reset", 0x800C9480u, "", 'v', 32, pp_thunk_records_reset, 'g' };

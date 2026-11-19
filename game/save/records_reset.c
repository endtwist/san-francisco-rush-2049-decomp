/*
 * records_reset — clears the global records.
 *
 * Calls records_tables_clear, fills the record owner table at 0x80151690 (12
 * tracks x 3 classes x 5 entries) with -1, then clears the 260-byte name table
 * at 0x80151968 and the 40 bytes at 0x80151A78.
 *
 * ROM: 0x800C9480 (168 bytes)
 *
 * Native: the owner table is 12 x 3 x 5 handles of the entries that own the best times; the model cuts it across several blocks, so
 * the function takes it as the typed shape RecordOwners (records_rows.h: the registry thunk reads it from the image and writes it
 * back; the caller passes the table once the model keeps it whole). The two name tables are cleared by the libc memset from the
 * model's blocks.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "save/records_rows.h"
#include "rom_calls.h"

#undef records_reset   /* rom_calls.h names every ROM function as a call macro; this file defines it */

void records_reset(RecordOwners *owners);

/* records_reset @ 0x800C9480 */
void records_reset(RecordOwners *owners)
{
    s32 i;
    s32 j;
    s32 k;
    records_tables_clear();
    for (i = 0; i < 12; i++)
        for (j = 0; j < 3; j++)
            for (k = 0; k < 5; k++)
                owners->entry[i][j][k] = (u32)-1;
    rom_memset(nat_map_n64(&coins.next_number_special), 0, 260);
    rom_memset(nat_map_n64(&arr_80151A78[0]), 0, 40);
}

PPRet pp_thunk_records_reset(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    RecordOwners owners;
    u8 raw[720];
    record_owners_get(&owners, raw);
    records_reset(&owners);
    record_owners_put(&owners, raw);
    return r;
}
const PPPortInfo pp_info_records_reset = { "records_reset", 0x800C9480u, "", 'v', 32, pp_thunk_records_reset, 'g' };

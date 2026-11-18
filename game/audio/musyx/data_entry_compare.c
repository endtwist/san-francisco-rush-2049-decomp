/*
 * data_entry_compare — bsearch comparator for the 8-byte curve, keymap and
 * macro table entries.
 *
 * Returns the difference of the u16 ids at offset 4 of the two entries.
 *
 * ROM: 0x80016E40 (40 bytes)
 */
#include "pp_rt.h"
#include "records.h"

s32 pp_data_entry_compare(u32 left, u32 right);

s32 pp_data_entry_compare(u32 left, u32 right)
{
    {
        return LDR(unk_80042670, left, key) - LDR(data_registry_112, right, id);
    }
}

PPRet pp_thunk_data_entry_compare(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_data_entry_compare(a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_data_entry_compare = { "data_entry_compare", 0x80016E40u, "ii", 'i', 32, pp_thunk_data_entry_compare, 'g' };

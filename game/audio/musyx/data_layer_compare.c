/*
 * data_layer_compare — bsearch comparator for the 12-byte layer table
 * entries.
 *
 * Returns the difference of the u16 ids at offset 4 of the two entries.
 *
 * ROM: 0x80016F58 (40 bytes)
 */
#include "pp_rt.h"

s32 pp_data_layer_compare(u32 left, u32 right);

s32 pp_data_layer_compare(u32 left, u32 right)
{
    {
        return pp_ld_u16(left + 4 /*PackedKey.key*/) - pp_ld_u16(right + 4 /*PackedKey.key*/);
    }
}

PPRet pp_thunk_data_layer_compare(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_data_layer_compare(a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_data_layer_compare = { "data_layer_compare", 0x80016F58u, "ii", 'i', 32, pp_thunk_data_layer_compare, 'g' };

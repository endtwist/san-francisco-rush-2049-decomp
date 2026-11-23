/*
 * data_fx_compare — bsearch comparator for SFX group entries.
 *
 * Returns the difference of the u16 SFX ids at offset 0 of the two 12-byte
 * entries.
 *
 * ROM: 0x80017018 (40 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "musyx_native.h"

s32 pp_data_fx_compare(const fx_search_key_t *left, const FxDescriptor *right);

s32 pp_data_fx_compare(const fx_search_key_t *left, const FxDescriptor *right)
{
    return left->key - right->key;
}

PPRet pp_thunk_data_fx_compare(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_data_fx_compare((const fx_search_key_t *)nat_ptr(a[0].v.i), (const FxDescriptor *)nat_ptr(a[1].v.i));
    return r;
}
const PPPortInfo pp_info_data_fx_compare = { "data_fx_compare", 0x80017018u, "ii", 'i', 32, pp_thunk_data_fx_compare, 'g' };

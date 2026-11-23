/*
 * data_sdir_compare — bsearch comparator for sample directory records.
 *
 * Returns the difference of the u16 sample ids at offset 0 of the two
 * 28-byte records.
 *
 * ROM: 0x80016CE0 (16 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "musyx_native.h"

s32 pp_data_sdir_compare(const sample_search_key_t *left, const SampleRecord *right);

s32 pp_data_sdir_compare(const sample_search_key_t *left, const SampleRecord *right)
{
    return left->key - right->identifier;
}

PPRet pp_thunk_data_sdir_compare(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_data_sdir_compare((const sample_search_key_t *)nat_ptr(a[0].v.i), (const SampleRecord *)nat_ptr(a[1].v.i));
    return r;
}
const PPPortInfo pp_info_data_sdir_compare = { "data_sdir_compare", 0x80016CE0u, "ii", 'i', 32, pp_thunk_data_sdir_compare, 'g' };

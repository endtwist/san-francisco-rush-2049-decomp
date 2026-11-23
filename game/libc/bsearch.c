/*
 * bsearch — C library binary search (bsearch).
 *
 * Searches `n` elements of `size` bytes starting at `base` for `key`, calling the
 * comparison function `compar(key, element)` and returning the matching element or NULL.
 * Returns NULL at once when n or size is 0. After the halving loop it makes one last comparison
 * against the single remaining candidate.
 *
 * Native: typed pointers and a comparison function pointer. The steps are those of nat_table_search (native/nat_search.h), which this
 * returns the element of. compare_names_15 is the 15-character name comparison the texture and palette name search of the resource banks
 * passes (0x80095120); the venue header search and the model name search pass the comparators of race/race_load.c.
 *
 * ROM: 0x80092C58 (296 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat_search.h"

const void *nat_bsearch(const void *key, const void *base, u32 n, u32 size, NatTableCompare compare);
s32 compare_names_15(const void *key, const void *element);

extern s32 pp_validate_and_call(const char *a, const char *b);   /* audio/validate_and_call.c (0x80095120) */

/* 0x80095120: the name compare of at most 15 characters; -1 when either text is missing */
s32 compare_names_15(const void *key, const void *element)
{
    return pp_validate_and_call((const char *)key, (const char *)element);
}

/* bsearch @ 0x80092C58 */
const void *nat_bsearch(const void *key, const void *base, u32 n, u32 size, NatTableCompare compare)
{
    s32 index;

    if (n == 0 || size == 0)
        return NULL;
    index = nat_table_search(base, n, size, key, compare);
    if (index < 0)
        return NULL;
    return (const u8 *)base + (size_t)index * size;
}

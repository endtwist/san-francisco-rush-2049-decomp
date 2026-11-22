/*
 * nat_search.h -- the game's table search (the library routine at 0x80092C58) on a typed table: the same steps as the original, with a
 * comparison function instead of a ROM code address and element indexes instead of addresses.
 *
 * A miss on the low side keeps the half below the middle; a miss on the high side moves the base past the middle and drops one more
 * element when the count is even; after the loop the element at the base is tested once more. (This is not the C library's bsearch: the
 * result for a table that is not sorted by the comparison, or that holds duplicates, is the one the game's routine gives.)
 */
#ifndef NAT_SEARCH_H
#define NAT_SEARCH_H
#include <stddef.h>
#include "native/types.h"

typedef s32 (*NatTableCompare)(const void *key, const void *element);

/* returns the index of the matching element of the `count` elements of `stride` bytes at `table`, or -1 */
static inline s32 nat_table_search(const void *table, u32 count, size_t stride, const void *key, NatTableCompare compare)
{
    const u8 *bytes = (const u8 *)table;
    u32 base = 0;
    u32 end = count;
    u32 n = count;

    while (n != 0) {
        u32 mid = base + n / 2;
        s32 result = compare(key, bytes + (size_t)mid * stride);

        if (result < 0) {
            n = n / 2;
        } else if (result > 0) {
            base = mid + 1;
            n = n / 2 - ((n & 1) ? 0 : 1);
        } else {
            return (s32)mid;
        }
    }
    if (base < end && compare(key, bytes + (size_t)base * stride) == 0)
        return (s32)base;
    return -1;
}

#endif

/*
 * sndBSearch — MusyX: generic binary search.
 *
 * Searches `count` elements of `size` bytes from `base` for `key`, calling
 * the comparator `compare(key, element)` (negative means search lower).
 * Returns the matching element, or NULL if there is none.
 *
 * The callers pass one of the three comparators below (musyx_search.h): by
 * entry id, by sample directory record identifier or by effect descriptor key.
 *
 * ROM: 0x8001E864 (204 bytes)
 */
#include <stddef.h>
#include "native/types.h"
#include "musyx_native.h"
#include "musyx_search.h"

/* the id of an entry of the curve, keymap, macro and layer tables (each starts with a payload word and the id halfword after it) against the key */
s32 snd_entry_id_compare(const void *key, const void *element)
{
    return (s32)*(const u16 *)key - (s32)((const CurveEntry *)element)->id;
}

s32 snd_sdir_compare(const void *key, const void *element)
{
    return (s32)*(const u16 *)key - (s32)sdir_id((const u8 *)element);
}

s32 snd_fx_compare(const void *key, const void *element)
{
    return (s32)*(const u16 *)key - (s32)fx_desc_key((const u8 *)element);
}

void *sndBSearch(const void *key, const void *base, s32 count, s32 size, SndCompare compare)
{
    s32 low;
    s32 high;
    s32 middle;
    s32 result;
    const u8 *element;
    if (count != 0) {
        low = 1;
        high = count;
        do {
            middle = (low + high) >> 1;
            /* the original's 32-bit address arithmetic: the offset wraps at 32 bits and a negative one lies before base (a negative count compares one element there) */
            element = (const u8 *)base + (ptrdiff_t)(s32)((u32)size * (u32)(middle - 1));
            result = compare(key, element);
            if (result == 0) {
                return (void *)element;
            }
            if (result < 0) {
                high = middle - 1;
            } else {
                low = middle + 1;
            }
        } while (high >= low);
    }
    return NULL;
}

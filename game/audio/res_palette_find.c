/*
 * res_palette_find — finds a named resource in the loaded resource banks (the
 * name does not match).
 *
 * Despite the name nothing is loaded. It copies `name` to a local buffer,
 * clamps the bank range to lo..hi (hi defaults to the last bank, lang.language banks) and, for each bank that is loaded, binary-searches
 * its sorted 24-byte palette records (palette_tabs[bank]: base and count) for the name.
 * Returns the record and stores the id (record index | bank << 10) in
 * the u16 at `out`; if there is no match returns NULL and stores 0. Callers use
 * the record's colour pointer (+20).
 *
 * ROM: 0x800B0F68 (364 bytes)
 * Native: the records are the loader's NlPalette array of the bank; the search is the halving loop of the C library bsearch (with its final
 * comparison of the single remaining candidate) over strcmp of the key and the record's name.
 */
#include <string.h>
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "native/loaders/nl_objs.h"
s8 pp_res_slot_loaded_get(s32 arg0);

void *pp_res_palette_find(const char *name, u16 *out, s8 lo, s8 hi);

/* the record of `table[0..count)` named `key`, or NULL: the search of bsearch, which compares the middle record of each halving and the one
 * left over at the end */
static NlPalette *palette_search(const char *key, NlPalette *table, u32 count)
{
    NlPalette *base = table;
    NlPalette *end = table + count;
    NlPalette *mid;
    u32 n = count;
    s32 order;

    if (n == 0)
        return NULL;
    while (n != 0) {
        mid = base + n / 2;
        order = strcmp(key, mid->name);
        if (order < 0) {
            n = n / 2;
        } else if (order > 0) {
            base = mid + 1;
            n = n / 2 - ((n & 1) ? 0u : 1u);
        } else {
            return mid;
        }
    }
    if (base < end && strcmp(key, base->name) == 0)
        return base;
    return NULL;
}

/* Finds `name` in the loaded palette banks and returns the record, storing its id (record index | bank << 10) in *out, or returns NULL and
 * stores 0. */
void *pp_res_palette_find(const char *name, u16 *out, s8 lo, s8 hi)
{
    s32 i;
    NlPalette *found = NULL;
    char key[32];
    strcpy(key, name);
    if (lo < 0)
        lo = 0;
    if (hi < 0 || hi >= lang.language)
        hi = (s8)(lang.language - 1);
    for (i = lo; i <= hi; i++) {
        if ((s8)pp_res_slot_loaded_get(i) == 0)
            continue;
        found = palette_search(key, NAT_AT(palette_tabs, i).pal, (u32)palette_tabs[i].count);
        if (found != NULL)
            break;
    }
    if (found == NULL) {
        *out = 0;
        return NULL;
    }
    *out = (u16)((s32)(found - palette_tabs[i].pal) | (i << 10));
    return found;
}

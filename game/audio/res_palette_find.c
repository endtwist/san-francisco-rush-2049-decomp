/*
 * res_palette_find — finds a named palette in the loaded resource banks.
 *
 * It copies `name` to a local buffer, clamps the bank range to lo..hi (hi defaults to the last bank, lang.language banks) and, for each bank
 * that is loaded, binary-searches its sorted palette records (palette_tabs[bank]: records and count) for the name. Returns the record and
 * stores the id (record index | bank << 10) in *out; if there is no match returns NULL and stores 0. Callers use the record's colour data.
 *
 * The records are the loader's NlPalette array of the bank; the search is the game's table search (lib_bsearch) over strcmp of the key and the
 * record's name.
 *
 * ROM: 0x800B0F68 (364 bytes)
 */
#include <string.h>
#include "pp_rt.h"
#include "native/types.h"
#include "native/layout.h"
#include "native/array_bounds.h"
#include "native/loaders/nl_objs.h"
#include "native/search.h"
s8 pp_res_slot_loaded_get(s32 arg0);
const void *lib_bsearch(const void *key, const void *base, u32 n, u32 size, LibTableCompare compare);   /* libc/bsearch.c */

/* The text the string compare of the table search sees at a palette record: the 16 bytes of NlPalette.name, and when the name has no end inside them
 * the bytes that follow (first, last and the spare halfword, in the big-endian order of the record); the compare ends at the first zero byte on
 * either side. */
static s32 palette_compare(const void *key, const void *element)
{
    const NlPalette *p = (const NlPalette *)element;
    char text[21];

    memcpy(text, p->name, 16);
    text[16] = (char)p->first;
    text[17] = (char)p->last;
    text[18] = (char)(p->spare >> 8);
    text[19] = (char)p->spare;
    text[20] = 0;
    return strcmp((const char *)key, text);
}

/* Finds `name` in the loaded palette banks and returns the record, storing its id (record index | bank << 10) in *out, or returns NULL and
 * stores 0. */
void *res_palette_find(const char *name, u16 *out, s8 lo, s8 hi)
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
        found = (NlPalette *)lib_bsearch(key, ARRAY_AT(palette_tabs, i).pal, (u32)ARRAY_AT(palette_tabs, i).count, sizeof(NlPalette), palette_compare);
        if (found != NULL)
            break;
    }
    if (found == NULL) {
        *out = 0;
        return NULL;
    }
    *out = (u16)((s32)(found - ARRAY_AT(palette_tabs, i).pal) | (i << 10));
    return found;
}

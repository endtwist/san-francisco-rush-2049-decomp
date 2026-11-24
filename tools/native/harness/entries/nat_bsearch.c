/*
 * nat_bsearch -- hand entry of the harness (tools/native/harness/entries/README).
 *
 * The original was called with N64 addresses (the key text, the table of entries) and a ROM code address for the comparison; the native search takes
 * host pointers and a comparison function. The entry reads the table (count * size bytes) and the key (a text of at most 64 bytes) into buffers
 * registered in the address map, hands over the comparison function the code address names (the callers' three comparators; the two of race_load.c take
 * the N64 addresses of the two texts, so the adapters map the pointers back; dc-direct in tools/native/dc_headers.tsv), and maps the entry the search
 * returns back to its N64 address.
 */
#include "native/types.h"
#include "native/nat_nb.h"
#include "native/nat_search.h"

const void *nat_bsearch(const void *key, const void *base, u32 n, u32 size, NatTableCompare compare);
s32 compare_names_15(const void *key, const void *element);
extern s32 race_load_cmp_name(u32 a, u32 b);      /* race/race_load.c (0x8009508C) */
extern s32 race_load_cmp_name4(u32 a, u32 b);     /* race/race_load.c (0x8008AD48) */

static s32 dc_cmp_name(const void *key, const void *element) { return race_load_cmp_name(nat_map_n64(key), nat_map_n64(element)); }
static s32 dc_cmp_name4(const void *key, const void *element) { return race_load_cmp_name4(nat_map_n64(key), nat_map_n64(element)); }

static PPRet dc_thunk_nat_bsearch(const PPArg *a)
{
    PPRet r;
    NatTableCompare compare;
    u32 n = a[2].v.i, size = a[3].v.i;
    u8 *key, *table;
    const void *found;

    memset(&r, 0, sizeof r);
    if (a[4].v.i == 0x80095120u)
        compare = compare_names_15;
    else if (a[4].v.i == 0x8009508Cu)
        compare = dc_cmp_name;
    else if (a[4].v.i == 0x8008AD48u)
        compare = dc_cmp_name4;
    else {
        pp_fault("bsearch: comparison function outside the known set", a[4].v.i);
        return r;
    }
    if ((u64)n * size > 0x100000u)
        pp_fault("bsearch: table outside the RAM", n);
    key = nb_load(a[0].v.i, 64, NULL);
    table = nb_load(a[1].v.i, n * size, NULL);
    found = nat_bsearch(key, table, n, size, compare);
    r.i = found != NULL ? nat_map_n64(found) : 0;
    nb_free(table);
    nb_free(key);
    return r;
}
const PPPortInfo dc_info_nat_bsearch = { "bsearch", 0x80092C58u, "iiiii", 'i', 32, dc_thunk_nat_bsearch, 'g' };

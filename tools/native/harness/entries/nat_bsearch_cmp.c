/*
 * nat_bsearch_cmp.c -- the comparison adapters of the bsearch entry (entries/nat_bsearch.c), compiled with the function under test (`dc-with:` in
 * tools/native/dc_headers.tsv) so that the comparators they call are wrapped like any callee of it: answered from the recording (dc-answer), logged by their
 * ROM address.
 *
 * The two comparators of race/race_load.c take the N64 addresses of the two texts; the search hands them host pointers, so the adapters map them back.
 */
#include "native/types.h"
#include "native/nat.h"

extern s32 race_load_cmp_name(u32 a, u32 b);      /* race/race_load.c (0x8009508C) */
extern s32 race_load_cmp_name4(u32 a, u32 b);     /* race/race_load.c (0x8008AD48) */

s32 dc_bsearch_cmp_name(const void *key, const void *element) { return race_load_cmp_name(nat_map_n64(key), nat_map_n64(element)); }
s32 dc_bsearch_cmp_name4(const void *key, const void *element) { return race_load_cmp_name4(nat_map_n64(key), nat_map_n64(element)); }

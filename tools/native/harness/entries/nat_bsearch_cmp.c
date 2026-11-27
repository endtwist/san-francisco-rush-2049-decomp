/*
 * nat_bsearch_cmp.c -- the comparison adapters of the bsearch entry (entries/nat_bsearch.c), compiled with the function under test (`dc-with:` in
 * tools/native/dc_headers.tsv) so that the comparators they call are wrapped like any callee of it: answered from the recording (dc-answer), logged by their
 * ROM address.
 *
 * race_load_cmp_name (race/race_load.c) takes the N64 addresses of the two texts; the search hands it host pointers, so the adapter maps them back.
 * The original's second comparator 0x8008AD48 (strcmp of both names + 4) has no function in the game any more: race_load_venue's world_entry_find
 * compares the names itself. The recorded bsearch calls of the venue load still name it, so it is defined here for the answered calls.
 */
#include <string.h>
#include "native/types.h"
#include "native/nat.h"
#include "../tools/native/harness/nat_ser.h"

extern s32 race_load_cmp_name(u32 a, u32 b);      /* race/race_load.c (0x8009508C) */

s32 dc_bsearch_cmp_name(const void *key, const void *element) { return race_load_cmp_name(nat_map_n64(key), nat_map_n64(element)); }
s32 race_load_cmp_name4(const void *key, const void *element) { return strcmp((const char *)key + 4, (const char *)element + 4); }
s32 dc_bsearch_cmp_name4(const void *key, const void *element) { return race_load_cmp_name4(key, element); }

/*
 * name_table_find_or_add — finds a name in the high-score name table, or adds it.
 *
 * Compares the name (strcmp) with the entries of the table at 0x80151968 / 0x80151A78 and returns the index of a match; otherwise copies it (strcpy) into a free or replaced entry and returns that index.
 *
 * ROM: 0x800F1D04 (888 bytes)
 * Native: the name table is name_table[20] (13-byte names), the ages arr_80151A78[20] and the score tables arr_80151690[12].name_index[15] (heap_types.spec); the strcmp / strcpy callees still take N64 addresses (nat_map_n64) until they are converted; an index past a table is a fault (NAT_AT); the oldest-name search starts from entry 0 (the original left its result unset when no age was above 0, which the +1 on every age rules out).
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "native/nat_idx.h"
#include "rom_calls.h"

s16 pp_name_table_find_or_add(const u8 *name);

/* The high-score name table: 20 names of 13 bytes (name_table), the age of each (arr_80151A78), and the score tables that refer to a name by
 * its index (arr_80151690[track].name_index[15], -1: none). The strcmp / strcpy callees still take N64 addresses (nat_map_n64): the native
 * strcmp / strcpy replace them when those callees are converted. */
s16 pp_name_table_find_or_add(const u8 *name)
{
    s16 uses[20];
    s16 i;
    s16 j;
    s16 k;
    s16 oldest;
    s16 best = 0;
    u32 name_addr = nat_map_n64((void *)name);
    s32 slot;
    u32 victim;

    for (i = 0; i < 20; i++) {
        NAT_AT(arr_80151A78, i) = (u16)(NAT_AT(arr_80151A78, i) + 1);
    }
    for (i = 0; i < 20; i++) {
        if (rom_strcmp(nat_map_n64(&NAT_AT(name_table, i)), name_addr) == 0) {
            NAT_AT(arr_80151A78, i) = 0;
            return i;
        }
    }
    for (i = 0; i < 20; i++) {
        if (NAT_AT(name_table, i).chars[0] == 0) {
            rom_strcpy(nat_map_n64(&NAT_AT(name_table, i)), name_addr);
            NAT_AT(arr_80151A78, i) = 0;
            return i;
        }
    }
    for (i = 0; i < 20; i++) {
        uses[i] = 0;
    }
    for (j = 0; j < 12; j++) {
        for (k = 0; k < 15; k++) {
            slot = NAT_AT(rank_ids[NAT_IDX(j, 12)].id, k);
            if (slot >= 0 && slot < 20) {
                uses[slot] = (s16)(uses[slot] + 1);
            }
        }
    }
    for (i = 0; i < 20; i++) {
        if (uses[i] == 0) {
            rom_strcpy(nat_map_n64(&NAT_AT(name_table, i)), name_addr);
            NAT_AT(arr_80151A78, i) = 0;
            return i;
        }
    }
    oldest = 0;
    for (i = 0; i < 20; i++) {
        if (oldest < NAT_AT(arr_80151A78, i)) {
            oldest = (s16)NAT_AT(arr_80151A78, i);
            best = i;
        }
    }
    victim = (u32)best;
    for (j = 0; j < 12; j++) {
        for (k = 0; k < 15; k++) {
            if ((u32)NAT_AT(rank_ids[NAT_IDX(j, 12)].id, k) == victim) {
                NAT_AT(rank_ids[NAT_IDX(j, 12)].id, k) = -1;
            }
        }
    }
    rom_strcpy(nat_map_n64(&NAT_AT(name_table, best)), name_addr);
    NAT_AT(arr_80151A78, best) = 0;
    return best;
}

PPRet pp_thunk_name_table_find_or_add(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    r.i = (u32)pp_name_table_find_or_add((const u8 *)nat_ptr(a[0].v.i));
    return r;
}
const PPPortInfo pp_info_name_table_find_or_add = { "name_table_find_or_add", 0x800F1D04u, "i", 'i', 16, pp_thunk_name_table_find_or_add, 'g' };

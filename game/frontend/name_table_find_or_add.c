/*
 * name_table_find_or_add — finds a name in the high-score name table, or adds it.
 *
 * Ages every entry of name_table by one, then returns the index of the entry equal to the name (its age is reset). Otherwise the name is stored in the
 * first empty entry, or in an entry no score table refers to, or in the oldest entry (which is cleared out of the score tables first), and that index
 * is returned.
 *
 * ROM: 0x800F1D04 (888 bytes)
 */
#include "native/types.h"
#include "native/nat_bounds.h"
#include "native/nat_idx.h"
#include "native/rank_id.h"
s32 pp_strcmp(const u8 *s1, const u8 *s2);
u8 *pp_strcpy(u8 *dest, const u8 *src);

/* The high-score name table: 20 names of 13 bytes (name_table), the age of each (name_table_ages), and the score tables that refer to a name by
 * its index (rank_ids[track].id[15], none: -1). */
s16 pp_name_table_find_or_add(const u8 *name)
{
    s16 uses[20];
    s16 i;
    s16 j;
    s16 k;
    s16 oldest;
    s16 best = 0;
    s32 slot;
    NatIndexUnion victim;

    for (i = 0; i < 20; i++) {
        NAT_AT(name_table_ages, i) = (u16)(NAT_AT(name_table_ages, i) + 1);
    }
    for (i = 0; i < 20; i++) {
        if (pp_strcmp(NAT_AT(name_table, i).chars, name) == 0) {
            NAT_AT(name_table_ages, i) = 0;
            return i;
        }
    }
    for (i = 0; i < 20; i++) {
        if (NAT_AT(name_table, i).chars[0] == 0) {
            pp_strcpy(NAT_AT(name_table, i).chars, name);
            NAT_AT(name_table_ages, i) = 0;
            return i;
        }
    }
    for (i = 0; i < 20; i++) {
        NAT_AT(uses, i) = 0;
    }
    for (j = 0; j < 12; j++) {
        for (k = 0; k < 15; k++) {
            slot = rank_id_name_row_below(NAT_AT(rank_ids[NAT_IDX(j, 12)].id, k), 20);
            if (slot >= 0) {
                uses[slot] = (s16)(uses[slot] + 1);
            }
        }
    }
    for (i = 0; i < 20; i++) {
        if (NAT_AT(uses, i) == 0) {
            pp_strcpy(NAT_AT(name_table, i).chars, name);
            NAT_AT(name_table_ages, i) = 0;
            return i;
        }
    }
    oldest = 0;
    for (i = 0; i < 20; i++) {
        if (oldest < NAT_AT(name_table_ages, i)) {
            oldest = (s16)NAT_AT(name_table_ages, i);
            best = i;
        }
    }
    victim = rank_id_name_row(best);
    for (j = 0; j < 12; j++) {
        for (k = 0; k < 15; k++) {
            if (rank_id_same(NAT_AT(rank_ids[NAT_IDX(j, 12)].id, k), victim)) {
                NAT_AT(rank_ids[NAT_IDX(j, 12)].id, k) = rank_id_none();
            }
        }
    }
    pp_strcpy(NAT_AT(name_table, best).chars, name);
    NAT_AT(name_table_ages, best) = 0;
    return best;
}

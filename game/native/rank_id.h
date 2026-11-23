/*
 * rank_id.h -- the owner ids of the ranked record lists (rank_ids[].id) and of the name entry (name_entry_source[].owner).
 *
 * An id names who set an entry of the best-time lists: a player's profile handle or a ghost node (the pointer to that record), a row of the name table (the
 * index the name entry chose for a name that no profile owns) or nothing (an empty entry). The record pointers are ordinary typed pointers of the model;
 * the other two are values that no record holds, so they are the pointer-only values of the address map (nat.h, tokens) and keep the word the lists hold
 * in the image: a row index is the token of its index (row 0 is the null pointer, the word 0), "none" the token of -1. Native code builds and reads them only here.
 */
#ifndef RANK_ID_H
#define RANK_ID_H
#include "native/nat.h"
#include "native/nat_none.h"

/* an entry that no one owns */
static inline void *rank_id_none(void) { return nat_none_ptr(); }
/* the id of the name-table row `row` */
static inline void *rank_id_name_row(s32 row) { return nat_map_host((u32)row); }
/* the entry is empty */
static inline int rank_id_is_none(const void *id) { return nat_is_none_ptr(id); }
/* the row of the name table the entry names when that row is below `limit` (an owner record and an empty entry are none), else -1 */
static inline s32 rank_id_name_row_below(const void *id, u32 limit)
{
    u32 row;

    if (id == NULL) {
        row = 0;        /* the word 0 is the null pointer: row 0 */
    } else if (nat_is_token(id)) {
        row = nat_map_n64(id);
    } else {
        return -1;
    }
    return row < limit ? (s32)row : -1;
}
/* the record an owner id names: the pointer itself, or - for a record the lists imported before it was an object - the object the address now maps to */
static inline void *rank_id_record(void *id) { return nat_is_token(id) ? nat_map_host(nat_map_n64(id)) : id; }
/* two ids are the same entry owner: the same record or pointer-only value; a record the lists imported before it was an object is a pointer-only value of its
 * address, so a pointer-only value against a record is compared by the record's address */
static inline int rank_id_same(const void *a, const void *b)
{
    return a == b || ((nat_is_token(a) || nat_is_token(b)) && nat_map_n64(a) == nat_map_n64(b));
}
#endif

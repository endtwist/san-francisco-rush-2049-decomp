/*
 * rank_id.h -- the owner ids of the ranked record lists (rank_ids[].id) and of the name entry (name_entry_source[].owner).
 *
 * An id names who set an entry of the best-time lists: a player's profile handle or a ghost node (the record), a row of the name table (the index the
 * name entry chose for a name that no profile owns) or nothing (an empty entry, -1). The original keeps all three in one word; the model's id is the
 * union of the record pointer and the row (NatIndexUnion, nat.h): row 0 is the word 0, so an id that names no record and row 0 are the same id.
 */
#ifndef RANK_ID_H
#define RANK_ID_H
#include "pp_rt.h"
#include "native/nat_index_union.h"

/* an entry that no one owns */
static inline NatIndexUnion rank_id_none(void) { NatIndexUnion id; id.index = -1; return id; }
/* the id of the name-table row `row` */
static inline NatIndexUnion rank_id_name_row(s32 row) { NatIndexUnion id; id.index = row; return id; }
/* the id of an owner record (a profile handle, a ghost node) */
static inline NatIndexUnion rank_id_owner(void *record) { NatIndexUnion id; id.owner = record; return id; }
/* the entry is empty */
static inline int rank_id_is_none(NatIndexUnion id) { return id.index == -1; }
/* the row of the name table the entry names when that row is below `limit` (an owner record and an empty entry are none), else -1 */
static inline s32 rank_id_name_row_below(NatIndexUnion id, u32 limit)
{
    if (!nat_index_union_is_index(id) || id.index == -1)
        return -1;
    return (u32)id.index < limit ? (s32)id.index : -1;
}
/* the record an owner id names (NULL for a row or an empty entry) */
static inline void *rank_id_record(NatIndexUnion id) { return nat_index_union_is_index(id) ? NULL : id.owner; }
/* two ids are the same entry owner: the same record, the same row or both empty */
static inline int rank_id_same(NatIndexUnion a, NatIndexUnion b) { return a.index == b.index; }
#endif

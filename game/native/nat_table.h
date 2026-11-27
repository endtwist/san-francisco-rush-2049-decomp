/*
 * nat_table.h -- record `index` of a table of fixed-stride records that a typed pointer of the state names the first record of.
 *
 * The loaders and the heap hand out tables of records at a fixed stride (the road's collision faces and vertices behind g_polys / g_verts, the
 * moving-collision items and bodies, a scene's animation keys, a flipbook sequence's items, the sound priority tree's nodes ...). The model types the
 * pointer to the first record but keeps no native array behind it: each record is the object of its struct at its own place in the table, made
 * the first time it is asked for and the same native object on every later call (nat_obj_at). The game's code reaches a record by the table's
 * first record and its index, as the original indexes the table; the place of the record is the table's place plus index times the stride, here.
 *
 *   nat_table_record(sid, first, index, stride)   record `index` of struct `sid` of the table whose first record `first` names (stride: the
 *                                                 distance of two records in the original's table)
 *   NAT_TABLE_RECORD(Type, first, index, stride)  the same, typed
 *   NAT_TABLE_NEW(Type, first, index, stride)     record `index` of a table that starts there now (a new zeroed record: the payload of an allocation the
 *                                                 table is laid out over)
 *   nat_table_place(first, index, stride)         the bytes of entry `index` of such a table whose entries have no record type in the model (a view)
 *   nat_table_index(first, p, stride)             the index of the entry `p` names in the table of `first` (p at or past first)
 *   NAT_RECORD_AT(Type, p)                        the record of struct Type that starts where `p` points: a pointer the model types as another
 *                                                 record names it (the original's word holds either record at its place)
 */
#ifndef NAT_TABLE_H
#define NAT_TABLE_H
#include "native/types.h"
#include "native/nat.h"

static inline void *nat_table_record(s32 sid, const void *first, s32 index, u32 stride)
{
    return nat_obj_at(sid, nat_map_n64(first) + (u32)index * stride);
}

static inline void *nat_table_place(const void *first, s32 index, u32 stride)
{
    return nat_map_host(nat_map_n64(first) + (u32)index * stride);
}

static inline s32 nat_table_index(const void *first, const void *p, u32 stride)
{
    return (s32)((nat_map_n64(p) - nat_map_n64(first)) / stride);
}

#define NAT_TABLE_RECORD(Type, first, index, stride) ((Type *)nat_table_record(NAT_SID_##Type, (first), (s32)(index), (stride)))
#define NAT_TABLE_NEW(Type, first, index, stride) ((Type *)nat_obj_new(NAT_SID_##Type, nat_map_n64(first) + (u32)(s32)(index) * (stride)))
/* the record of struct Type over a payload whose first `bytes` bytes keep what the block holds (the original's heap allocator does not clear) */
#define NAT_RECORD_NEW(Type, payload, bytes) ((Type *)nat_obj_new_bytes(NAT_SID_##Type, nat_map_n64(payload), (bytes)))   /* a new zeroed record that is the payload's `bytes` */
#define NAT_RECORD_REUSE(Type, payload, bytes) ((Type *)nat_obj_reuse_bytes(NAT_SID_##Type, nat_map_n64(payload), (bytes)))
#define NAT_RECORD_AT(Type, p) ((Type *)nat_table_record(NAT_SID_##Type, (p), 0, 0u))

#endif

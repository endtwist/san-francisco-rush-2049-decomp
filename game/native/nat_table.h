/*
 * nat_table.h -- record `index` of a table of fixed-stride records over a heap place that a typed pointer of the state names the first record of.
 *
 * The loaders and the heap hand out tables of records at a fixed stride laid out over a payload's bytes (the road's collision faces and vertices
 * behind g_polys / g_verts, the moving-collision items and bodies, a scene's animation keys, the venue's placement scenes and model nodes, the sound
 * priority tree's nodes ...). The model types the pointer to the first record; the record at index i is the view of its type at the place
 * index * stride bytes on (nat_heap.h: views): read from the arena bytes the first time it is asked for, the same native record on every later
 * call while it holds the bytes. A record of another type asked for over the same bytes takes them over (the original's code reads one place as
 * records of more than one type).
 *
 *   NAT_TABLE_RECORD(Type, first, index, stride)  record `index` of struct Type of the table whose first record `first` names (stride: the
 *                                                 distance of two records in the original's table)
 *   NAT_TABLE_NEW(Type, first, index, stride)     record `index` of a table that starts there now (a new zeroed record: the payload of an
 *                                                 allocation the table is laid out over)
 *   nat_table_place(first, index, stride)         the bytes of entry `index` of such a table whose entries have no record type in the model
 *   nat_table_index(first, p, stride)             the index of the entry `p` names in the table of `first` (p at or past first)
 *   NAT_RECORD_AT(Type, p)                        the record of struct Type that starts at the heap place `p` (a pointer the model types as
 *                                                 another record names it: the original's word holds either record at its place)
 *   NAT_RECORD_REUSE(Type, payload, bytes)        the record of struct Type over a payload whose first `bytes` bytes keep what the block holds
 */
#ifndef NAT_TABLE_H
#define NAT_TABLE_H
#include "native/types.h"
#include "native/nat.h"
#include "../tools/native/harness/nat_ser.h"   /* nat_obj_at / nat_map_n64 until the heap views (lane multiview) replace them */
#include "native/nat_heap.h"

static inline void *nat_table_record(s32 sid, const void *first, s32 index, u32 stride)
{
    return nat_heap_view(sid, first, index * (s32)stride);
}

static inline void *nat_table_place(const void *first, s32 index, u32 stride)
{
    return nat_heap_place_at(first, index * (s32)stride);
}

static inline s32 nat_table_index(const void *first, const void *p, u32 stride)
{
    return nat_heap_place_offset(first, p) / (s32)stride;
}

#define NAT_TABLE_RECORD(Type, first, index, stride) ((Type *)nat_table_record(NAT_SID_##Type, (first), (s32)(index), (stride)))
#define NAT_TABLE_NEW(Type, first, index, stride) ((Type *)nat_heap_view_new(NAT_SID_##Type, (first), (s32)(index) * (s32)(stride)))
/* the record of struct Type over a payload whose first `bytes` bytes keep what the block holds (the original's heap allocator does not clear) */
#define NAT_RECORD_REUSE(Type, payload, bytes) ((Type *)nat_heap_record_reuse(NAT_SID_##Type, (payload), (bytes)))
#define NAT_RECORD_AT(Type, p) ((Type *)nat_heap_view(NAT_SID_##Type, (p), 0))

#endif

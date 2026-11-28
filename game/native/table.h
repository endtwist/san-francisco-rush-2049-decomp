/*
 * table.h -- record `index` of a table of fixed-stride records over a heap place that a typed pointer of the state names the first record of.
 *
 * The loaders and the heap hand out tables of records at a fixed stride laid out over a payload's bytes (the road's collision faces and vertices
 * behind g_polys / g_verts, the moving-collision items and bodies, a scene's animation keys, the venue's placement scenes and model nodes, the sound
 * priority tree's nodes ...). The model types the pointer to the first record; the record at index i is the view of its type at the place
 * index * stride bytes on (heap.h: views): read from the arena bytes the first time it is asked for, the same native record on every later
 * call while it holds the bytes. A record of another type asked for over the same bytes takes them over (the original's code reads one place as
 * records of more than one type).
 *
 *   TABLE_RECORD(Type, first, index, stride)  record `index` of struct Type of the table whose first record `first` names (stride: the
 *                                                 distance of two records in the original's table)
 *   TABLE_NEW(Type, first, index, stride)     record `index` of a table that starts there now (a new zeroed record: the payload of an
 *                                                 allocation the table is laid out over)
 *   table_place(first, index, stride)         the bytes of entry `index` of such a table whose entries have no record type in the model
 *   table_index(first, p, stride)             the index of the entry `p` names in the table of `first` (p at or past first)
 *   RECORD_AT(Type, p)                        the record of struct Type that starts at the heap place `p` (a pointer the model types as
 *                                                 another record names it: the original's word holds either record at its place)
 *   RECORD_REUSE(Type, payload, bytes)        the record of struct Type over a payload whose first `bytes` bytes keep what the block holds
 */
#ifndef NATIVE_TABLE_H
#define NATIVE_TABLE_H
#include "native/types.h"
#include "native/layout.h"
#include "native/heap.h"

static inline void *table_record(s32 sid, const void *first, s32 index, u32 stride)
{
    return heap_view(sid, first, index * (s32)stride);
}

static inline void *table_place(const void *first, s32 index, u32 stride)
{
    return heap_place_at(first, index * (s32)stride);
}

static inline s32 table_index(const void *first, const void *p, u32 stride)
{
    return heap_place_offset(first, p) / (s32)stride;
}

#define TABLE_RECORD(Type, first, index, stride) ((Type *)table_record(SID_##Type, (first), (s32)(index), (stride)))
#define TABLE_NEW(Type, first, index, stride) ((Type *)heap_view_new(SID_##Type, (first), (s32)(index) * (s32)(stride)))
/* the record of struct Type over a payload whose first `bytes` bytes keep what the block holds (the original's heap allocator does not clear) */
#define RECORD_REUSE(Type, payload, bytes) ((Type *)heap_record_reuse(SID_##Type, (payload), (bytes)))
#define RECORD_AT(Type, p) ((Type *)heap_view(SID_##Type, (p), 0))

#endif

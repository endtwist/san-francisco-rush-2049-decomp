/*
 * poly_native.h -- the polygon-record pool of game/render.
 *
 * 200 records (poly_records): a header (PolyRecord: vertex count, 0 = free, flags, texture parameter, z) and four vertices. The vertices are four
 * arrays of the record stride, so vertex k of record r is poly_vertices_k[r]. A record is named by its index; poly_record_index turns a pointer to
 * a record (what a pool node holds, EffectObj.handle) into the index.
 */
#ifndef POLY_NATIVE_H
#define POLY_NATIVE_H
#include <stddef.h>
#include "native/types.h"
#include "native/array_bounds.h"

#define POLY_RECORD(i) ARRAY_AT(poly_records, i)

/* vertex k of polygon record `record`: the four vertices are the record's run of 20-byte vertices, which the model keeps as four tables; a vertex
 * past the four names what the original's address names after them (overrun_row: vertex 0 and 1 of the record give the vertex stride) */
static inline PolyVertex *poly_vertex(s32 record, s32 k)
{
    switch (k) {
    case 0: return &ARRAY_AT(poly_vertices_0, record);
    case 1: return &ARRAY_AT(poly_vertices_1, record);
    case 2: return &ARRAY_AT(poly_vertices_2, record);
    case 3: return &ARRAY_AT(poly_vertices_3, record);
    default: return (PolyVertex *)overrun_row(&ARRAY_AT(poly_vertices_0, record), &ARRAY_AT(poly_vertices_1, record), sizeof(PolyVertex), (u32)k, __LINE__);
    }
}

/* The index of a record of the pool (a fault when the pointer is no record of it). */
static inline s32 poly_record_index(const PolyRecord *record)
{
    ptrdiff_t index = record - poly_records;

    if (index < 0 || index >= (ptrdiff_t)(sizeof poly_records / sizeof poly_records[0]))
        pp_fault("poly record outside the pool", (u32)index);
    return (s32)index;
}

#endif

/*
 * poly_native.h -- the polygon-record pool as the native conversion of game/render sees it.
 *
 * 200 records of 88 bytes at 0x8015B268 (heap_types.spec, lane r1-B4): a header (PolyRecord: vertex count, 0 = free, flags, texture
 * parameter, z) and four vertices of 20 bytes inline from +8. The vertices are four arrays of the record stride, so vertex k of record r
 * is poly_vertices_k[r]. A record is named by its index; the N64 address of record r is that of poly_records[r], which the thunks and the
 * calls to functions not yet converted get from the address map (nat_map_n64), never by arithmetic.
 */
#ifndef POLY_NATIVE_H
#define POLY_NATIVE_H
#include "native/types.h"
#include "native/nat_bounds.h"

#define POLY_RECORD(i) NAT_AT(poly_records, i)

static inline PolyVertex *poly_vertex(s32 record, s32 k)
{
    switch (nat_index(k, 4, __LINE__)) {
    case 0: return &NAT_AT(poly_vertices_0, record);
    case 1: return &NAT_AT(poly_vertices_1, record);
    case 2: return &NAT_AT(poly_vertices_2, record);
    default: return &NAT_AT(poly_vertices_3, record);
    }
}

/* thunk side: the index of the record at an N64 address (a fault when the address is no record of the pool) */
static inline s32 poly_record_of(u32 n64)
{
    u32 offset = n64 - 0x8015B268u;

    if (offset % 88u != 0 || offset / 88u >= 200u)
        pp_fault("poly record address outside the pool", n64);
    return (s32)(offset / 88u);
}

#endif

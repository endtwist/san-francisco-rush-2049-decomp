/*
 * poly_native.h -- the polygon-record pool of game/render.
 *
 * 200 records (poly_records): a header (PolyRecord: vertex count, 0 = free, flags, texture parameter, z) and four vertices. The vertices are four
 * arrays of the record stride, so vertex k of record r is poly_vertices_k[r]. A record is named by its index; poly_record_of turns the address of
 * a record (what a caller outside the native state holds) back into the index.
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

/* The index of the record at an N64 address (a fault when the address is no record of the pool). */
static inline s32 poly_record_of(u32 n64)
{
    u32 offset = n64 - 0x8015B268u;

    if (offset % 88u != 0 || offset / 88u >= 200u)
        pp_fault("poly record address outside the pool", n64);
    return (s32)(offset / 88u);
}

#endif

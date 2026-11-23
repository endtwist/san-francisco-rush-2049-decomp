/*
 * prim_alloc — allocates a polygon record and fills it.
 *
 * Finds the first inactive record in the pool at 0x8015B268 (88 bytes each, at
 * most 200; returns 0 if full), grows the pool count 0x801613B4 and its
 * high-water mark 0x8014269C when needed, stores `flags` (plus 0x400 and the
 * texture index `parameter` when `indexed`), then calls poly_record_set with the
 * vertex count `active`, positions `vertices`, and colour. Returns the record.
 *
 * ROM: 0x800A78BC (252 bytes)
 */
#include "native/types.h"
#include "native/ptr_placeholders.h"
#include "poly_native.h"
#include "thunk_words.h"

s32 prim_alloc(s32 active, const Vec3 *vertices, u16 parameter, const u32 *color, u16 flags, s32 indexed);
void poly_record_set(s32 record, s32 count, const Vec3 *positions, u16 parameter, const u32 *color, u16 flags, s32 indexed);

/* Takes the first free record of the pool (a record with a vertex count of 0 below the pool's count, else the one at the count), grows the pool
 * count and its high-water mark, stores the flags (and the texture parameter when `indexed`), and has poly_record_set fill it in. Returns the
 * record's index, or -1 when all 200 are in use. `vertices` (the positions) and `color` (the colour word) are handed on to poly_record_set. */
s32 prim_alloc(s32 active, const Vec3 *vertices, u16 parameter, const u32 *color, u16 flags, s32 indexed)
{
    s32 i;

    for (i = 0; i < prim_pool.count; i++) {
        if (POLY_RECORD(i).count == 0)
            break;
    }
    if (i >= 200)
        return -1;
    if (i >= prim_pool.count)
        prim_pool.count = i + 1;
    if (prim_pool_high_water < prim_pool.count)
        prim_pool_high_water = prim_pool.count;
    POLY_RECORD(i).flags = flags;
    if (indexed) {
        POLY_RECORD(i).flags |= 1024;
        POLY_RECORD(i).parameter = parameter;
    }
    poly_record_set(i, active, vertices, parameter, color, 0, indexed);
    return i;
}

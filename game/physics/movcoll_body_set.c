/*
 * movcoll_body_set — fills one moving-collision body record.
 *
 * Takes an index, a velocity vector, a position vector and a matrix. The record is
 * the 64-byte entry at (word at 0x80150F38) + index*64: the matrix is copied to
 * +4, the position to +40 and the vector to +52.
 *
 * ROM: 0x800AB750 (128 bytes)
 *
 * dc-direct: 0x8008D6B0=math/mat3_copy.c
 */
#include "movcoll_native.h"

void mat3_copy(const f32 *src, f32 *dst);
void movcoll_body_set(s32 index, const f32 *vel, const f32 *pos, const f32 *mat);

/* movcoll_body_set @ 0x800AB750 */
void movcoll_body_set(s32 index, const f32 *vel, const f32 *pos, const f32 *mat)
{
    MovcollBody *body = movcoll_body(index);

    mat3_copy(mat, body->m);
    memcpy(body->pos, pos, sizeof body->pos);
    memcpy(body->vel, vel, sizeof body->vel);
}

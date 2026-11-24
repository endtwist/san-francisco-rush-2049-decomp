/*
 * movcoll_body_set -- fills one moving-collision body record.
 *
 * Takes an index, a velocity vector, a position vector and a matrix. The record is movcoll_bodies[index]: the matrix is copied to its m, the position
 * and the vector to the following members.
 *
 * ROM: 0x800AB750
 */
#include "movcoll_native.h"

void mat3_copy(const f32 *src, f32 *dst);
void movcoll_body_set(s32 index, const f32 *vel, const f32 *pos, const f32 *mat);

void movcoll_body_set(s32 index, const f32 *vel, const f32 *pos, const f32 *mat)
{
    MovcollBody *body = movcoll_body(index);

    mat3_copy(mat, body->m);
    memcpy(body->pos, pos, sizeof body->pos);
    memcpy(body->vel, vel, sizeof body->vel);
}

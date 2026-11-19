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
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_thunk.h"
#include "movcoll_native.h"
#include "rom_calls.h"
#undef movcoll_body_set   /* rom_calls.h: the registry call of this function */
#undef mat3_copy          /* the converted function, called directly */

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

PPRet pp_thunk_movcoll_body_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    f32 vel[3], pos[3], mat[9];
    u32 i;

    for (i = 0; i < 3; i++) {
        vel[i] = nt_rdf(a[1].v.i + 4 * i);
        pos[i] = nt_rdf(a[2].v.i + 4 * i);
    }
    for (i = 0; i < 9; i++)
        mat[i] = nt_rdf(a[3].v.i + 4 * i);
    movcoll_body_set((s32)a[0].v.i, vel, pos, mat);
    return r;
}
const PPPortInfo pp_info_movcoll_body_set = { "movcoll_body_set", 0x800AB750u, "iiii", 'v', 32, pp_thunk_movcoll_body_set, 'g' };

/*
 * rotateuv — applies three axis rotations to a matrix.
 *
 * `arg0` points at three floats (rx, ry, rz) and `arg1` is the matrix: it calls
 * mat3_rotate_y(ry), then mat3_rotate_x(rx), then mat3_rotate_z(rz) on it, in that
 * order.
 *
 * ROM: 0x800D03DC (72 bytes)
 * Native: the angles are a float[3]; the matrix is only passed on to the three rotate calls (registry calls on its address) and is not read or written here.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_nb.h"

void mat3_rotate_x(f32 angle, f32 (*uv)[3]);
void mat3_rotate_y(f32 angle, f32 (*uv)[3]);
void mat3_rotate_z(f32 angle, f32 (*uv)[3]);
void pp_rotateuv(const f32 *angles, f32 *mat);

/* Rotates the matrix `mat` about y by angles[1], then x by angles[0], then z by angles[2] (mat3_rotate_y / _x / _z). */
void pp_rotateuv(const f32 *angles, f32 *mat)
{
    mat3_rotate_y(angles[1], (f32 (*)[3])mat);
    mat3_rotate_x(angles[0], (f32 (*)[3])mat);
    mat3_rotate_z(angles[2], (f32 (*)[3])mat);
}

PPRet pp_thunk_rotateuv(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    f32 *angles = nb_load_f32(a[0].v.i, 3, NULL);
    pp_rotateuv(angles, (f32 *)nat_ptr(a[1].v.i));
    nb_free(angles);
    return r;
}
const PPPortInfo pp_info_rotateuv = { "rotateuv", 0x800D03DCu, "ii", 'v', 32, pp_thunk_rotateuv, 'g' };

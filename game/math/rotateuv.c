/*
 * rotateuv — applies three axis rotations to a matrix.
 *
 * `angles` holds three floats (rx, ry, rz) and `mat` is the matrix: it calls
 * mat3_rotate_y(ry), then mat3_rotate_x(rx), then mat3_rotate_z(rz) on it, in that
 * order. The matrix is only passed on to the three rotate calls.
 *
 * ROM: 0x800D03DC (72 bytes)
 */
#include "native/types.h"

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

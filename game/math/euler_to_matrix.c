/*
 * euler_to_matrix — builds a 3x3 rotation matrix from three Euler angles.
 *
 * `angle` points at three floats (x, y, z rotation in radians) and `matrix` receives
 * nine floats, three per row. It computes sin and cos of each angle with sinf and
 * cosf and fills the matrix with the usual products of the three rotations
 * (row 2 holds -sy*cx, sx and cy*cx in columns 0..2).
 *
 * ROM: 0x8008D764 (268 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_thunk_buf.h"
#include "rom_calls.h"

#undef euler_to_matrix   /* rom_calls.h names every ROM function as a call macro; this file defines it */

void euler_to_matrix(f32 (*matrix)[3], const f32 *angle);

/* euler_to_matrix @ 0x8008D764 */
void euler_to_matrix(f32 (*matrix)[3], const f32 *angle)
{
    f32 cx;
    f32 sx;
    f32 cy;
    f32 sy;
    f32 cz;
    f32 sz;
    f32 product;
    cx = rom_cosf(angle[0]);
    sx = rom_sinf(angle[0]);
    cy = rom_cosf(angle[1]);
    sy = rom_sinf(angle[1]);
    cz = rom_cosf(angle[2]);
    sz = rom_sinf(angle[2]);
    product = sy * sx;
    matrix[2][1] = sx;
    matrix[0][0] = cy * cz - product * sz;
    matrix[1][0] = cy * sz + product * cz;
    matrix[2][0] = -sy * cx;
    matrix[0][1] = -cx * sz;
    matrix[1][1] = cx * cz;
    product = cy * sx;
    matrix[0][2] = sy * cz + product * sz;
    matrix[1][2] = sy * sz - product * cz;
    matrix[2][2] = cy * cx;
}

PPRet pp_thunk_euler_to_matrix(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    f32 m[3][3], m0[3][3], ang[3];
    nat_words_get(a[0].v.i, m, 9);
    nat_words_get(a[1].v.i, ang, 3);
    memcpy(m0, m, sizeof m0);
    euler_to_matrix(m, ang);
    nat_words_put(a[0].v.i, m, m0, 9);
    return r;
}
const PPPortInfo pp_info_euler_to_matrix = { "euler_to_matrix", 0x8008D764u, "ii", 'v', 32, pp_thunk_euler_to_matrix, 'g' };

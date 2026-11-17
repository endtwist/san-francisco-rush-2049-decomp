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
#include "rom_calls.h"

void pp_euler_to_matrix(u32 matrix, u32 angle);

/* euler_to_matrix @ 0x8008D764 */
void pp_euler_to_matrix(u32 matrix, u32 angle)
{
    {
        f32 cx;
        f32 sx;
        f32 cy;
        f32 sy;
        f32 cz;
        f32 sz;
        f32 product;
        cx = rom_cosf(pp_ld_f32(angle + 0 * 4u));
        sx = rom_sinf(pp_ld_f32(angle + 0 * 4u));
        cy = rom_cosf(pp_ld_f32(angle + 1 * 4u));
        sy = rom_sinf(pp_ld_f32(angle + 1 * 4u));
        cz = rom_cosf(pp_ld_f32(angle + 2 * 4u));
        sz = rom_sinf(pp_ld_f32(angle + 2 * 4u));
        product = sy * sx;
        pp_st_f32(matrix + 2 * 12u + 1 * 4u, sx);
        pp_st_f32(matrix + 0 * 12u + 0 * 4u, cy * cz - product * sz);
        pp_st_f32(matrix + 1 * 12u + 0 * 4u, cy * sz + product * cz);
        pp_st_f32(matrix + 2 * 12u + 0 * 4u, -sy * cx);
        pp_st_f32(matrix + 0 * 12u + 1 * 4u, -cx * sz);
        pp_st_f32(matrix + 1 * 12u + 1 * 4u, cx * cz);
        product = cy * sx;
        pp_st_f32(matrix + 0 * 12u + 2 * 4u, sy * cz + product * sz);
        pp_st_f32(matrix + 1 * 12u + 2 * 4u, sy * sz - product * cz);
        pp_st_f32(matrix + 2 * 12u + 2 * 4u, cy * cx);
    }
}

PPRet pp_thunk_euler_to_matrix(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_euler_to_matrix(a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_euler_to_matrix = { "euler_to_matrix", 0x8008D764u, "ii", 'v', 32, pp_thunk_euler_to_matrix, 'g' };

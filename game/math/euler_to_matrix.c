/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : euler_to_matrix
 *   ROM addr : 0x8008D764   size: 268 bytes   image: game (0x80086A50)
 *   subsystem: render
 *   source   : SFRush2049-decomp/src/blob/euler_to_matrix.c (byte-matched; lock src/blob/euler_to_matrix.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/math/euler_to_matrix.c (see docs/058). */
#include "pp_rt.h"

void pp_euler_to_matrix(u32 matrix, u32 angle);

/* euler_to_matrix @ 0x8008D764: mechanically ported by port.py */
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
        cx = pp_call_f(0x800088F0u, "f", "cosf", 1, pp_af(pp_ld_f32(angle + 0 * 4u)));
        sx = pp_call_f(0x80008730u, "f", "sinf", 1, pp_af(pp_ld_f32(angle + 0 * 4u)));
        cy = pp_call_f(0x800088F0u, "f", "cosf", 1, pp_af(pp_ld_f32(angle + 1 * 4u)));
        sy = pp_call_f(0x80008730u, "f", "sinf", 1, pp_af(pp_ld_f32(angle + 1 * 4u)));
        cz = pp_call_f(0x800088F0u, "f", "cosf", 1, pp_af(pp_ld_f32(angle + 2 * 4u)));
        sz = pp_call_f(0x80008730u, "f", "sinf", 1, pp_af(pp_ld_f32(angle + 2 * 4u)));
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

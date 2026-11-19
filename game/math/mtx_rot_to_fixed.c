/*
 * mtx_rot_to_fixed — converts the 3x3 rotation of a float matrix to the N64 fixed-point format.
 *
 * `matrix` is a float matrix with 16-byte rows, of which the first three entries of
 * three rows are used. Each entry is scaled by 65536 and written in the 16.16
 * split layout of the RSP Mtx structure: the integer halves, two entries per
 * word, in the first 32 bytes of `fixed` and the fraction halves in the next 32.
 * The fourth row is set to (0, 0, 0, 1), so the translation is zero.
 *
 * ROM: 0x8009E8B4 (292 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_view.h"

void mtx_rot_to_fixed(const f32 *matrix, u32 *fixed);

/* mtx_rot_to_fixed @ 0x8009E8B4: `matrix` has 16-byte rows (4 floats), `fixed` is the 64-byte RSP Mtx (8 integer words, then 8 fraction words) */
void mtx_rot_to_fixed(const f32 *matrix, u32 *fixed)
{
    u32 *integer = fixed;
    s32 i;
    for (i = 0; i < 3; i++) {
        s32 first = pp_f2i_s32(matrix[i * 4 + 0] * 65536.0f);
        s32 second = pp_f2i_s32(matrix[i * 4 + 1] * 65536.0f);
        *integer = ((u32)first & 0xFFFF0000u) | ((u32)second >> 16);
        integer[8] = ((u32)first << 16) | ((u32)second & 0xFFFF);
        integer++;
        first = pp_f2i_s32(matrix[i * 4 + 2] * 65536.0f);
        *integer = (u32)first & 0xFFFF0000u;
        integer[8] = (u32)first << 16;
        integer++;
    }
    integer[0] = 0;
    integer[8] = 0;
    integer[1] = 1;
    integer[9] = 0;
}

PPRet pp_thunk_mtx_rot_to_fixed(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    f32 matrix[12];
    u32 fixed[16];
    nat_f32_in(matrix, a[0].v.i, 12);      /* three rows of 16 bytes; the fourth float of a row is not read */
    nat_u32_in(fixed, a[1].v.i, 16);
    mtx_rot_to_fixed(matrix, fixed);
    nat_u32_out(fixed, a[1].v.i, 16);
    return r;
}
const PPPortInfo pp_info_mtx_rot_to_fixed = { "mtx_rot_to_fixed", 0x8009E8B4u, "ii", 'v', 32, pp_thunk_mtx_rot_to_fixed, 'g' };

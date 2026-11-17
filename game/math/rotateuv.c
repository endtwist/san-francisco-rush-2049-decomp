/*
 * rotateuv — applies three axis rotations to a matrix.
 *
 * `arg0` points at three floats (rx, ry, rz) and `arg1` is the matrix: it calls
 * mat3_rotate_y(ry), then mat3_rotate_x(rx), then mat3_rotate_z(rz) on it, in that
 * order.
 *
 * ROM: 0x800D03DC (72 bytes)
 */
#include "pp_rt.h"

void pp_rotateuv(u32 arg0, u32 arg1);

/* rotateuv */
void pp_rotateuv(u32 arg0, u32 arg1)
{
    {
        pp_call_v(0x80090E9Cu, "fi", "mat3_rotate_y", 2, pp_af(pp_ld_f32(arg0 + 4 * 1u)), pp_ai(arg1));
        pp_call_v(0x80090F44u, "fi", "mat3_rotate_x", 2, pp_af(pp_ld_f32(arg0 + 0 * 1u)), pp_ai(arg1));
        pp_call_v(0x8009EA68u, "fi", "mat3_rotate_z", 2, pp_af(pp_ld_f32(arg0 + 8 * 1u)), pp_ai(arg1));
    }
}

PPRet pp_thunk_rotateuv(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_rotateuv(a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_rotateuv = { "rotateuv", 0x800D03DCu, "ii", 'v', 32, pp_thunk_rotateuv, 'g' };

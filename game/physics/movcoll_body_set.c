/*
 * movcoll_body_set — fills one moving-collision body record.
 *
 * Takes an index, a velocity vector, a position vector and a matrix. The record is
 * the 64-byte entry at (word at 0x80150F38) + index*64: the matrix is copied to
 * +4, the position to +40 and the vector to +52.
 *
 * ROM: 0x800AB750 (128 bytes)
 */
#include "pp_rt.h"

void pp_movcoll_body_set(s32 arg0, u32 arg1, u32 arg2, u32 arg3);

void pp_movcoll_body_set(s32 arg0, u32 arg1, u32 arg2, u32 arg3)
{
    {
        u32 p;
        u32 q;
        p = (u32)((arg0 << 6) + pp_ld_s32(0x80150F38u));
        q = arg1;
        pp_call_v(0x8008D6B0u, "ii", "math_utility", 2, pp_ai(arg3), pp_ai(p + 4 * 1u));
        pp_st_f32(p + (u32)pp_div_s32(40, 4) * 4u, pp_ld_f32(arg2 + 0 * 4u));
        pp_st_f32(p + (u32)pp_div_s32(44, 4) * 4u, pp_ld_f32(arg2 + 1 * 4u));
        pp_st_f32(p + (u32)pp_div_s32(48, 4) * 4u, pp_ld_f32(arg2 + 2 * 4u));
        pp_st_f32(p + (u32)pp_div_s32(52, 4) * 4u, pp_ld_f32(q + 0 * 4u));
        pp_st_f32(p + (u32)pp_div_s32(56, 4) * 4u, pp_ld_f32(q + 1 * 4u));
        pp_st_f32(p + (u32)pp_div_s32(60, 4) * 4u, pp_ld_f32(q + 2 * 4u));
    }
}

PPRet pp_thunk_movcoll_body_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_movcoll_body_set((s32)a[0].v.i, a[1].v.i, a[2].v.i, a[3].v.i);
    return r;
}
const PPPortInfo pp_info_movcoll_body_set = { "movcoll_body_set", 0x800AB750u, "iiii", 'v', 32, pp_thunk_movcoll_body_set, 'g' };

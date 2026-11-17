/*
 * gfx_setup_fc — rotates three float triples in their x/z components.
 *
 * For `angle` beyond +-0.001 rad, each of the three 12-byte vectors at `uv`
 * gets (x, z) replaced by (x*cos + z*sin, z*cos - x*sin); y is untouched.
 * Smaller angles leave the vectors alone.
 *
 * ROM: 0x8009EB10 (168 bytes)
 */
#include "pp_rt.h"

void pp_gfx_setup_fc(f32 angle, u32 uv);

void pp_gfx_setup_fc(f32 angle, u32 uv)
{
    {
        f32 ut;
        f32 sint;
        f32 cost;
        s32 i;
        if (angle < -0.001f || angle > 0.001f)
            {
                sint = pp_call_f(0x80008730u, "f", "sinf", 1, pp_af(angle));
                cost = pp_call_f(0x800088F0u, "f", "cosf", 1, pp_af(angle));
                for (i = 0; i < 3; i++)
                    {
                        ut = pp_ld_f32(uv + (u32)i * 12u + 0 * 4u) * cost + pp_ld_f32(uv + (u32)i * 12u + 2 * 4u) * sint;
                        pp_st_f32(uv + (u32)i * 12u + 2 * 4u, pp_ld_f32(uv + (u32)i * 12u + 2 * 4u) * cost - pp_ld_f32(uv + (u32)i * 12u + 0 * 4u) * sint);
                        pp_st_f32(uv + (u32)i * 12u + 0 * 4u, ut);
                    }
            }
    }
}

PPRet pp_thunk_gfx_setup_fc(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_gfx_setup_fc(a[0].v.f, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_gfx_setup_fc = { "gfx_setup_fc", 0x8009EB10u, "fi", 'v', 32, pp_thunk_gfx_setup_fc, 'g' };

/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : asin_acos_kernel
 *   ROM addr : 0x8009C3F8   size: 452 bytes   image: game (0x80086A50)
 *   subsystem: objects
 *   source   : SFRush2049-decomp/src/blob/groups/frontier_particle_knot/group.c (byte-matched; lock src/blob/groups/frontier_particle_knot/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/math/asin_acos_kernel.c (see docs/058). */
#include "pp_rt.h"

f32 pp_asin_acos_kernel(f32 x, s32 flag);

/* asin_acos_kernel @ 0x8009C3F8: mechanically ported by port.py */
f32 pp_asin_acos_kernel(f32 x, s32 flag)
{
    {
        f32 g;
        f32 y;
        f32 r;
        s32 i;
        y = fabsf(x);
        i = flag;
        if (y < 2.3e-10f)
            {
                r = y;
            }
        else
            if (y >= 1.0f)
                {
                    r = 1.5707964f;
                }
            else
                {
                    if (y > 0.5f)
                        {
                            i = 1 - flag;
                            g = ((0.5f - y) + 0.5f) / 2.0f;
                            y = sqrtf(g);
                            y = -(y + y);
                        }
                    else
                        {
                            g = y * y;
                        }
                    r = ((((((-0.69674575f * g + 10.152522f) * g + -39.68886f) * g + 57.20823f) * g + -27.368494f) * g) / (((((g + -23.823858f) * g + 150.95271f) * g + -381.86304f) * g + 417.14432f) * g + -164.21097f)) * y + y;
                }
        if (flag != 0)
            {
                if (x < 0.0f)
                    {
                        r = (pp_ld_f32(0x8011F010u + (u32)(i + 2) * 4u) + r) + pp_ld_f32(0x8011F010u + (u32)(i + 2) * 4u);
                    }
                else
                    {
                        r = (pp_ld_f32(0x8011F010u + (u32)i * 4u) - r) + pp_ld_f32(0x8011F010u + (u32)i * 4u);
                    }
            }
        else
            {
                r = (pp_ld_f32(0x8011F010u + (u32)i * 4u) + r) + pp_ld_f32(0x8011F010u + (u32)i * 4u);
                if (x < 0.0f)
                    {
                        r = -r;
                    }
            }
        return r;
    }
}

PPRet pp_thunk_asin_acos_kernel(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.f = pp_asin_acos_kernel(a[0].v.f, (s32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_asin_acos_kernel = { "asin_acos_kernel", 0x8009C3F8u, "fi", 'f', 32, pp_thunk_asin_acos_kernel, 'g' };

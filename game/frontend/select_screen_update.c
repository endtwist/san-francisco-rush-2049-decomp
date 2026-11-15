/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : select_screen_update
 *   ROM addr : 0x800BFD68   size: 36 bytes   image: game (0x80086A50)
 *   subsystem: frontend
 *   source   : SFRush2049-decomp/src/blob/groups/frontier_particle_knot/group.c (byte-matched; lock src/blob/groups/frontier_particle_knot/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/select_screen_update.c (see docs/058). */
#include "pp_rt.h"

static f32 pp_func_8009C3F8(f32 x, s32 flag);
f32 pp_select_screen_update(f32 input);

static /* func_8009C3F8 @ 0x8009C3F8: mechanically ported by port.py */
f32 pp_func_8009C3F8(f32 x, s32 flag)
{
    {
        f32 g;
        f32 y;
        f32 r;
        s32 i;
        (y = (f32)(fabsf(x)));
        (i = (s32)(flag));
        if ((y < 0x1.f9c67e0000000p-33f))
            {
                (r = (f32)(y));
            }
        else
            if ((y >= 0x1.0000000000000p+0f))
                {
                    (r = (f32)(0x1.921fb60000000p+0f));
                }
            else
                {
                    if ((y > 0x1.0000000000000p-1f))
                        {
                            (i = (s32)((1 - flag)));
                            (g = (f32)((((((0x1.0000000000000p-1f - y)) + 0x1.0000000000000p-1f)) / 0x1.0000000000000p+1f)));
                            (y = (f32)(sqrtf(g)));
                            (y = (f32)((-((y + y)))));
                        }
                    else
                        {
                            (g = (f32)((y * y)));
                        }
                    (r = (f32)(((((((((((((((((((-0x1.64bbdc0000000p-1f) * g) + 0x1.44e1760000000p+3f)) * g) + (-0x1.3d82ca0000000p+5f))) * g) + 0x1.c9aa740000000p+5f)) * g) + (-0x1.b5e55a0000000p+4f))) * g)) / ((((((((((((((g + (-0x1.7d2e860000000p+4f))) * g) + 0x1.2de7ca0000000p+7f)) * g) + (-0x1.7ddcf00000000p+8f))) * g) + 0x1.a124f20000000p+8f)) * g) + (-0x1.486c040000000p+7f)))) * y) + y)));
                }
        if ((flag != 0))
            {
                if ((x < 0x0.0p+0f))
                    {
                        (r = (f32)((((pp_ld_f32((0x8011F010u + (u32)((i + 2)) * 4u)) + r)) + pp_ld_f32((0x8011F010u + (u32)((i + 2)) * 4u)))));
                    }
                else
                    {
                        (r = (f32)((((pp_ld_f32((0x8011F010u + (u32)(i) * 4u)) - r)) + pp_ld_f32((0x8011F010u + (u32)(i) * 4u)))));
                    }
            }
        else
            {
                (r = (f32)((((pp_ld_f32((0x8011F010u + (u32)(i) * 4u)) + r)) + pp_ld_f32((0x8011F010u + (u32)(i) * 4u)))));
                if ((x < 0x0.0p+0f))
                    {
                        (r = (f32)((-r)));
                    }
            }
        return r;
    }
}

/* select_screen_update @ 0x800BFD68: mechanically ported by port.py */
f32 pp_select_screen_update(f32 input)
{
    {
        return pp_func_8009C3F8(input, 1);
    }
}

PPRet pp_thunk_select_screen_update(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.f = pp_select_screen_update((f32)a[0].v.f);
    return r;
}
const PPPortInfo pp_info_select_screen_update = { "select_screen_update", 0x800BFD68u, "f", 'f', 32, pp_thunk_select_screen_update, 'g' };

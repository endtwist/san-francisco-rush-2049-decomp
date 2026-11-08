/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800BFD8C
 *   ROM addr : 0x800BFD8C   size: 852 bytes   image: game (0x80086A50)
 *   subsystem: objects
 *   source   : SFRush2049-decomp/src/blob/groups/frontier_particle_knot/group.c (byte-matched; lock src/blob/groups/frontier_particle_knot/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800BFD8C.c (see docs/058). */
#include "pp_rt.h"

static f32 pp_func_8009C3F8(f32 x, s32 flag);
static f32 pp_select_screen_update(f32 input);
void pp_func_800BFD8C(f32 frac, u32 q1, u32 q2, u32 qr);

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

static /* select_screen_update @ 0x800BFD68: mechanically ported by port.py */
f32 pp_select_screen_update(f32 input)
{
    {
        return pp_func_8009C3F8(input, 1);
    }
}

/* func_800BFD8C @ 0x800BFD8C: mechanically ported by port.py */
void pp_func_800BFD8C(f32 frac, u32 q1, u32 q2, u32 qr)
{
    {
        f32 dp;
        f32 theta;
        f32 sint;
        f32 isint;
        f32 X1;
        f32 X2;
        s32 i;
        if ((frac < 0x1.0624de0000000p-10f))
            {
                (((pp_st_f32((qr + (u32)(0) * 4u), pp_ld_f32((q1 + (u32)(0) * 4u))), pp_st_f32((qr + (u32)(1) * 4u), pp_ld_f32((q1 + (u32)(1) * 4u)))), pp_st_f32((qr + (u32)(2) * 4u), pp_ld_f32((q1 + (u32)(2) * 4u)))), pp_st_f32((qr + (u32)(3) * 4u), pp_ld_f32((q1 + (u32)(3) * 4u))));
                return;
            }
        else
            if ((frac > 0x1.ff7cee0000000p-1f))
                {
                    (((pp_st_f32((qr + (u32)(0) * 4u), pp_ld_f32((q2 + (u32)(0) * 4u))), pp_st_f32((qr + (u32)(1) * 4u), pp_ld_f32((q2 + (u32)(1) * 4u)))), pp_st_f32((qr + (u32)(2) * 4u), pp_ld_f32((q2 + (u32)(2) * 4u)))), pp_st_f32((qr + (u32)(3) * 4u), pp_ld_f32((q2 + (u32)(3) * 4u))));
                    return;
                }
        (dp = (f32)(((((((pp_ld_f32((q1 + (u32)(0) * 4u)) * pp_ld_f32((q2 + (u32)(0) * 4u))) + (pp_ld_f32((q1 + (u32)(1) * 4u)) * pp_ld_f32((q2 + (u32)(1) * 4u)))) + (pp_ld_f32((q1 + (u32)(2) * 4u)) * pp_ld_f32((q2 + (u32)(2) * 4u)))) + (pp_ld_f32((q1 + (u32)(3) * 4u)) * pp_ld_f32((q2 + (u32)(3) * 4u))))) * 0x1.ff7cee0000000p-1f)));
        if ((dp < 0x0.0p+0f))
            {
                pp_st_f32((qr + (u32)(0) * 4u), (-pp_ld_f32((q2 + (u32)(0) * 4u))));
                pp_st_f32((qr + (u32)(1) * 4u), (-pp_ld_f32((q2 + (u32)(1) * 4u))));
                pp_st_f32((qr + (u32)(2) * 4u), (-pp_ld_f32((q2 + (u32)(2) * 4u))));
                pp_st_f32((qr + (u32)(3) * 4u), (-pp_ld_f32((q2 + (u32)(3) * 4u))));
                (dp = (f32)((-dp)));
            }
        else
            {
                (((pp_st_f32((qr + (u32)(0) * 4u), pp_ld_f32((q2 + (u32)(0) * 4u))), pp_st_f32((qr + (u32)(1) * 4u), pp_ld_f32((q2 + (u32)(1) * 4u)))), pp_st_f32((qr + (u32)(2) * 4u), pp_ld_f32((q2 + (u32)(2) * 4u)))), pp_st_f32((qr + (u32)(3) * 4u), pp_ld_f32((q2 + (u32)(3) * 4u))));
            }
        if ((dp < 0x1.f5c2900000000p-1f))
            {
                (theta = (f32)(pp_select_screen_update(dp)));
                (sint = (f32)(pp_call_f(0x80008730u, "f", "sinf", 1, pp_af(theta))));
                (isint = (f32)((0x1.0000000000000p+0f / sint)));
                (X1 = (f32)((pp_call_f(0x80008730u, "f", "sinf", 1, pp_af((((((f32)(1)) - frac)) * theta))) * isint)));
                (X2 = (f32)((pp_call_f(0x80008730u, "f", "sinf", 1, pp_af((frac * theta))) * isint)));
                for ((i = (s32)(0)); (i < 4); (i++))
                    {
                        pp_st_f32((qr + (u32)(i) * 4u), ((pp_ld_f32((q1 + (u32)(i) * 4u)) * X1) + (pp_ld_f32((qr + (u32)(i) * 4u)) * X2)));
                    }
            }
        else
            {
                for ((i = (s32)(0)); (i < 4); (i++))
                    {
                        (X1 = (f32)((pp_ld_f32((qr + (u32)(i) * 4u)) - pp_ld_f32((q1 + (u32)(i) * 4u)))));
                        if ((X1 > 0x1.0000000000000p+0f))
                            (X1 = (f32)((f32)X1 - (f32)(0x1.0000000000000p+1f)));
                        if ((X1 < (-0x1.0000000000000p+0f)))
                            (X1 = (f32)((f32)X1 + (f32)(0x1.0000000000000p+1f)));
                        pp_st_f32((qr + (u32)(i) * 4u), (pp_ld_f32((q1 + (u32)(i) * 4u)) + (frac * X1)));
                        if ((pp_ld_f32((qr + (u32)(i) * 4u)) > 0x1.0000000000000p+0f))
                            ({ u32 _t1 = (qr + (u32)(i) * 4u); pp_st_f32(_t1, (f32)((f32)pp_ld_f32(_t1) - (f32)(0x1.0000000000000p+1f))); });
                        else
                            if ((pp_ld_f32((qr + (u32)(i) * 4u)) < (-0x1.0000000000000p+0f)))
                                ({ u32 _t2 = (qr + (u32)(i) * 4u); pp_st_f32(_t2, (f32)((f32)pp_ld_f32(_t2) + (f32)(0x1.0000000000000p+1f))); });
                    }
            }
    }
}

PPRet pp_thunk_func_800BFD8C(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800BFD8C((f32)a[0].v.f, (u32)a[1].v.i, (u32)a[2].v.i, (u32)a[3].v.i);
    return r;
}
const PPPortInfo pp_info_func_800BFD8C = { "func_800BFD8C", 0x800BFD8Cu, "fiii", 'v', 32, pp_thunk_func_800BFD8C, 'g' };

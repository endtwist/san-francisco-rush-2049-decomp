/*
 * ForceApart — pushes the two cars of a collision pair apart.
 *
 * Takes the pair (a, b) and the contact direction; the car that is not the
 * `car` argument is the other one. The direction is normalised and scaled
 * by a constant (when its squared length is below a constant the push is
 * a fixed vector along x), rotated into each car's frame with the car's
 * basis (+0x7A0), and added to the force at +0x124 of `car` and subtracted
 * from that of the other car.
 *
 * ROM: 0x800CE1EC (364 bytes)
 */
#include "pp_rt.h"

void pp_ForceApart(u32 car, u32 a, u32 b, u32 dir);


void pp_ForceApart(u32 car, u32 a, u32 b, u32 dir)
{
    PP_FRAME(_fp, 24);
    {
        u32 other;
        f32 len;
        f32 mag;
        s32 i;
        if (car == a)
            {
                other = b;
            }
        else
            {
                other = a;
            }
        len = (pp_ld_f32(dir + 0 * 4u) * pp_ld_f32(dir + 0 * 4u) + pp_ld_f32(dir + 1 * 4u) * pp_ld_f32(dir + 1 * 4u)) + pp_ld_f32(dir + 2 * 4u) * pp_ld_f32(dir + 2 * 4u);
        if (len < pp_ld_f32(0x801240FCu))
            {
                pp_st_f32(_fp + 0 + 0 * 4u, pp_ld_f32(0x80124100u));
                pp_st_f32(_fp + 0 + 1 * 4u, 0.0f);
                pp_st_f32(_fp + 0 + 2 * 4u, 0.0f);
            }
        else
            {
                len = pp_ld_f32(0x80124104u) / sqrtf(len);
                for (i = 0; i < 3; i++)
                    {
                        pp_st_f32(_fp + 0 + (u32)i * 4u, pp_ld_f32(dir + (u32)i * 4u) * len);
                    }
            }
        pp_call_v(0x800A61B0u, "iii", "mat3_mul_vec3", 3, pp_ai(_fp + 0), pp_ai(_fp + 12), pp_ai(car + 1952 /*.unk7A0*/ + 0 * 12u));
        pp_st_f32(car + 292 /*.unk124*/ + 0 * 4u, pp_ld_f32(car + 292 /*.unk124*/ + 0 * 4u) + pp_ld_f32(_fp + 12 + 0 * 4u));
        pp_st_f32(car + 292 /*.unk124*/ + 1 * 4u, pp_ld_f32(car + 292 /*.unk124*/ + 1 * 4u) + pp_ld_f32(_fp + 12 + 1 * 4u));
        pp_st_f32(car + 292 /*.unk124*/ + 2 * 4u, pp_ld_f32(car + 292 /*.unk124*/ + 2 * 4u) + pp_ld_f32(_fp + 12 + 2 * 4u));
        pp_call_v(0x800A61B0u, "iii", "mat3_mul_vec3", 3, pp_ai(_fp + 0), pp_ai(_fp + 12), pp_ai(other + 1952 /*.unk7A0*/ + 0 * 12u));
        pp_st_f32(other + 292 /*.unk124*/ + 0 * 4u, pp_ld_f32(other + 292 /*.unk124*/ + 0 * 4u) - pp_ld_f32(_fp + 12 + 0 * 4u));
        pp_st_f32(other + 292 /*.unk124*/ + 1 * 4u, pp_ld_f32(other + 292 /*.unk124*/ + 1 * 4u) - pp_ld_f32(_fp + 12 + 1 * 4u));
        pp_st_f32(other + 292 /*.unk124*/ + 2 * 4u, pp_ld_f32(other + 292 /*.unk124*/ + 2 * 4u) - pp_ld_f32(_fp + 12 + 2 * 4u));
    }
}

PPRet pp_thunk_ForceApart(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_ForceApart(a[0].v.i, a[1].v.i, a[2].v.i, a[3].v.i);
    return r;
}
const PPPortInfo pp_info_ForceApart = { "ForceApart", 0x800CE1ECu, "iiii", 'v', 32, pp_thunk_ForceApart, 'g' };

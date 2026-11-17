/*
 * camera_follow_target — computes the force one tyre applies to the car.
 *
 * From the suspension compression, the opposite side's compression (anti-roll
 * spring), the spring rate and the damping (compression or rebound depending on
 * the sign of the tyre's vertical speed) it forms the normal force, limits it
 * between 0 and the car weight, and calls camera_dolly for the traction and side
 * force. Those are scaled by surface and car tables (0x80111130, 0x80110F80),
 * with a different factor for the rear tyres, and rotated into the world with
 * vec3_mul_mat3 into forcevec. The tyre's sideforce (+80) and traction (+84)
 * are stored.
 *
 * ROM: 0x800BCBB8 (812 bytes)
 */
#include "pp_rt.h"

void pp_camera_follow_target(u32 m, u32 tirev, u32 tireuvs, u32 tire, f32 torque, u32 forcevec, f32 suscomp, f32 otsuscomp, f32 springrate, f32 arspringrate, f32 cdamping, f32 rdamping, s32 poortract);

/* camera_follow_target @ 0x800BCBB8 */
void pp_camera_follow_target(u32 m, u32 tirev, u32 tireuvs, u32 tire, f32 torque, u32 forcevec, f32 suscomp, f32 otsuscomp, f32 springrate, f32 arspringrate, f32 cdamping, f32 rdamping, s32 poortract)
{
    PP_FRAME(_fp, 24);
    {
        f32 wheelalpha;
        f32 spd;
        f32 temp;
        f32 normal;
        f32 maxnorm;
        f32 damping;
        f32 arforce;
        if (suscomp > 0.0f && otsuscomp > 0.0f)
            {
                arforce = (suscomp - otsuscomp) * arspringrate;
            }
        else
            {
                arforce = 0.0f;
            }
        if (pp_ld_f32(tirev + 1 * 4u) < 0.0f)
            {
                damping = cdamping;
            }
        else
            {
                damping = rdamping;
            }
        if (suscomp > 1.0e1f)
            {
                if (pp_ld_f32(tirev + 1 * 4u) < 1.0f)
                    {
                        pp_st_f32(_fp + 8 + 1 * 4u, (((1.0f - pp_ld_f32(tirev + 1 * 4u)) * pp_ld_f32(m + 1472 /*.mass*/)) * -0.25f) * pp_ld_f32(m + 1592 /*.idt*/));
                    }
                else
                    {
                        pp_st_f32(_fp + 8 + 1 * 4u, (arforce + suscomp * springrate) - pp_ld_f32(tirev + 1 * 4u) * damping);
                    }
            }
        else
            if (suscomp > 0.0f)
                {
                    pp_st_f32(_fp + 8 + 1 * 4u, (arforce + suscomp * springrate) - pp_ld_f32(tirev + 1 * 4u) * damping);
                }
            else
                {
                    pp_st_f32(_fp + 8 + 1 * 4u, (f32)0);
                }
        pp_st_f32(_fp + 8 + 1 * 4u, pp_ld_f32(_fp + 8 + 1 * 4u) * (pp_ld_f32(m + 1592 /*.idt*/) * (pp_ld_f32(m + 1592 /*.idt*/) * pp_ld_f32(0x80123E10u) - pp_ld_f32(0x80123E14u))));
        normal = pp_ld_f32(_fp + 8 + 1 * 4u);
        if (normal < 0.0f)
            {
                normal = (f32)0;
                pp_st_f32(_fp + 8 + 1 * 4u, (f32)0);
            }
        else
            if (normal > pp_ld_f32(m + 1468 /*.weight*/))
                {
                    normal = pp_ld_f32(m + 1468 /*.weight*/);
                }
        pp_call_v(0x800BC2BCu, "iiffiii", "camera_dolly", 7, pp_ai(m), pp_ai(tirev), pp_af(normal), pp_af(torque), pp_ai(tire), pp_ai(_fp + 0), pp_ai(_fp + 4));
        if (tire == m + 1072 /*.tires*/ + 2 * 92u || tire == m + 1072 /*.tires*/ + 3 * 92u)
            {
                pp_st_f32(_fp + 4, pp_ld_f32(_fp + 4) * pp_ld_f32(0x80111130u + (u32)pp_ld_s8(m + 12 /*.unkC*/) * 12u + (u32)pp_ld_s8(m + 11 /*.unkB*/) * 4u));
                ({ u32 _t3 = _fp + 4; pp_st_f32(_t3, pp_ld_f32(_t3) * (1.0f + (pp_ld_f32(0x80110F80u + (u32)pp_ld_s8(m + 9 /*.unk9*/) * 24u + (u32)pp_ld_s16(m + 1012 /*.unk3F4*/) * 4u) - (f32)1) * (1.0f - fabsf(pp_ld_f32(m + 1824 /*.unk720*/))))); });
                pp_st_f32(_fp + 4, pp_ld_f32(_fp + 4) * pp_ld_f32(pp_ld_u32(m + 4 /*.sub*/) + 24 /*.unk18*/));
                pp_st_f32(_fp + 0, pp_ld_f32(_fp + 0) * (pp_ld_f32(m + 1456 /*.unk5B0*/) * (1.0f - pp_ld_f32(pp_ld_u32(m + 4 /*.sub*/) + 28 /*.unk1C*/) * pp_ld_f32(0x80123E18u))));
                if (poortract)
                    {
                        pp_st_f32(_fp + 0, pp_ld_f32(_fp + 0) * (pp_ld_s8(0x80142DB0u) == 2 ? pp_ld_f32(0x80123E1Cu) : pp_ld_f32(m + 1460 /*.unk5B4*/) * pp_ld_f32(0x80123E20u) + pp_ld_f32(0x80123E24u)));
                    }
            }
        pp_st_f32(_fp + 8 + 2 * 4u, pp_ld_f32(_fp + 4));
        pp_st_f32(_fp + 8 + 0 * 4u, pp_ld_f32(_fp + 0));
        pp_call_v(0x8009E820u, "iii", "vec3_mul_mat3", 3, pp_ai(_fp + 8), pp_ai(forcevec), pp_ai(tireuvs));
        pp_st_f32(tire + 80 /*.sideforce*/, pp_ld_f32(_fp + 0));
        pp_st_f32(tire + 84 /*.traction*/, pp_ld_f32(_fp + 4));
    }
}

PPRet pp_thunk_camera_follow_target(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_camera_follow_target(a[0].v.i, a[1].v.i, a[2].v.i, a[3].v.i, a[4].v.f, a[5].v.i, a[6].v.f, a[7].v.f, a[8].v.f, a[9].v.f, a[10].v.f, a[11].v.f, (s32)a[12].v.i);
    return r;
}
const PPPortInfo pp_info_camera_follow_target = { "camera_follow_target", 0x800BCBB8u, "iiiififfffffi", 'v', 32, pp_thunk_camera_follow_target, 'g' };

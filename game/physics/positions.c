/*
 * positions — car integrator: moves the car by its velocity and spin for one step.
 *
 * Takes the car. Saves the last world position (car+568), takes the local
 * acceleration and velocity into world space (car+532, +544), advances the world
 * position (car+556) by velocity * dt (car+1588) and rotates the orientation
 * (car+748) by angular velocity * dt via rotateuv; in game mode 4 the Euler angle
 * sum at car+736 is also advanced. Every 1024th frame (frame counter car+1808 & 1023
 * == 1023) the orientation is re-normalised (car_orientation_renormalize when the byte at
 * 0x801427A1 is set, otherwise each row by 1/|row|). The world velocity is taken
 * back into the car's frame, the largest tire-pressure excess over 0.5 (car+1500[4])
 * is turned into a lift of the car and the four tire entries are reset to 0.5, and
 * the world positions of the four tire contact points and four body corners are
 * rebuilt.
 *
 * ROM: 0x800D0424 (996 bytes)
 */
#include "pp_rt.h"

void pp_positions(u32 m);

void pp_positions(u32 m)
{
    PP_FRAME(_fp, 72);
    {
        u32 bp;
        u32 rwp;
        f32 movef;
        f32 mover;
        f32 rollang;
        s32 i;
        pp_st_f32(m + 568 /*MODELDAT.lastRWR*/ + 0 * 4u, pp_ld_f32(m + 556 /*MODELDAT.RWR*/ + 0 * 4u)), pp_st_f32(m + 568 /*MODELDAT.lastRWR*/ + 1 * 4u, pp_ld_f32(m + 556 /*MODELDAT.RWR*/ + 1 * 4u)), pp_st_f32(m + 568 /*MODELDAT.lastRWR*/ + 2 * 4u, pp_ld_f32(m + 556 /*MODELDAT.RWR*/ + 2 * 4u));
        pp_call_v(0x8009E820u, "iii", "vec3_mul_mat3", 3, pp_ai(m + 40 /*MODELDAT.A*/), pp_ai(m + 532 /*MODELDAT.RWA*/), pp_ai(m + 748 /*MODELDAT.UV*/ + 0 /*.fpuvs*/ + 0 * 12u));
        pp_call_v(0x8009E820u, "iii", "vec3_mul_mat3", 3, pp_ai(m + 64 /*MODELDAT.V*/), pp_ai(m + 544 /*MODELDAT.RWV*/), pp_ai(m + 748 /*MODELDAT.UV*/ + 0 /*.fpuvs*/ + 0 * 12u));
        pp_st_f32(_fp + 0 + 0 * 4u, pp_ld_f32(m + 544 /*MODELDAT.RWV*/ + 0 * 4u) * pp_ld_f32(m + 1588 /*MODELDAT.dt*/));
        pp_st_f32(_fp + 0 + 1 * 4u, pp_ld_f32(m + 544 /*MODELDAT.RWV*/ + 1 * 4u) * pp_ld_f32(m + 1588 /*MODELDAT.dt*/));
        pp_st_f32(_fp + 0 + 2 * 4u, pp_ld_f32(m + 544 /*MODELDAT.RWV*/ + 2 * 4u) * pp_ld_f32(m + 1588 /*MODELDAT.dt*/));
        pp_st_f32(m + 556 /*MODELDAT.RWR*/ + 0 * 4u, pp_ld_f32(_fp + 0 + 0 * 4u) + pp_ld_f32(m + 556 /*MODELDAT.RWR*/ + 0 * 4u));
        pp_st_f32(m + 556 /*MODELDAT.RWR*/ + 1 * 4u, pp_ld_f32(_fp + 0 + 1 * 4u) + pp_ld_f32(m + 556 /*MODELDAT.RWR*/ + 1 * 4u));
        pp_st_f32(m + 556 /*MODELDAT.RWR*/ + 2 * 4u, pp_ld_f32(_fp + 0 + 2 * 4u) + pp_ld_f32(m + 556 /*MODELDAT.RWR*/ + 2 * 4u));
        pp_st_f32(_fp + 0 + 0 * 4u, pp_ld_f32(m + 76 /*MODELDAT.W*/ + 0 * 4u) * pp_ld_f32(m + 1588 /*MODELDAT.dt*/));
        pp_st_f32(_fp + 0 + 1 * 4u, pp_ld_f32(m + 76 /*MODELDAT.W*/ + 1 * 4u) * pp_ld_f32(m + 1588 /*MODELDAT.dt*/));
        pp_st_f32(_fp + 0 + 2 * 4u, pp_ld_f32(m + 76 /*MODELDAT.W*/ + 2 * 4u) * pp_ld_f32(m + 1588 /*MODELDAT.dt*/));
        if (pp_ld_s32(0x8014A110u) == 4)
            {
                pp_st_f32(m + 736 /*MODELDAT.angle*/ + 0 * 4u, pp_ld_f32(_fp + 0 + 0 * 4u) + pp_ld_f32(m + 736 /*MODELDAT.angle*/ + 0 * 4u));
                pp_st_f32(m + 736 /*MODELDAT.angle*/ + 1 * 4u, pp_ld_f32(_fp + 0 + 1 * 4u) + pp_ld_f32(m + 736 /*MODELDAT.angle*/ + 1 * 4u));
                pp_st_f32(m + 736 /*MODELDAT.angle*/ + 2 * 4u, pp_ld_f32(_fp + 0 + 2 * 4u) + pp_ld_f32(m + 736 /*MODELDAT.angle*/ + 2 * 4u));
            }
        pp_call_v(0x800D03DCu, "ii", "rotateuv", 2, pp_ai(_fp + 0), pp_ai(m + 748 /*MODELDAT.UV*/));
        if ((pp_ld_s32(m + 1808 /*MODELDAT.frame*/) & 1023) == 1023)
            {
                if (pp_ld_s8(0x801427A1u) != 0)
                    {
                        pp_call_v(0x800CF290u, "i", "car_orientation_renormalize", 1, pp_ai(m));
                    }
                else
                    {
                        movef = pp_call_f(0x8008B424u, "i", "vec3_inv_len", 1, pp_ai(m + 748 /*MODELDAT.UV*/ + 0 /*.fpuvs*/ + 0 * 12u));
                        pp_st_f32(m + 748 /*MODELDAT.UV*/ + 0 /*.fpuvs*/ + 0 * 12u + 0 * 4u, pp_ld_f32(m + 748 /*MODELDAT.UV*/ + 0 /*.fpuvs*/ + 0 * 12u + 0 * 4u) * movef);
                        pp_st_f32(m + 748 /*MODELDAT.UV*/ + 0 /*.fpuvs*/ + 0 * 12u + 1 * 4u, pp_ld_f32(m + 748 /*MODELDAT.UV*/ + 0 /*.fpuvs*/ + 0 * 12u + 1 * 4u) * movef);
                        pp_st_f32(m + 748 /*MODELDAT.UV*/ + 0 /*.fpuvs*/ + 0 * 12u + 2 * 4u, pp_ld_f32(m + 748 /*MODELDAT.UV*/ + 0 /*.fpuvs*/ + 0 * 12u + 2 * 4u) * movef);
                        movef = pp_call_f(0x8008B424u, "i", "vec3_inv_len", 1, pp_ai(m + 748 /*MODELDAT.UV*/ + 0 /*.fpuvs*/ + 1 * 12u));
                        pp_st_f32(m + 748 /*MODELDAT.UV*/ + 0 /*.fpuvs*/ + 1 * 12u + 0 * 4u, pp_ld_f32(m + 748 /*MODELDAT.UV*/ + 0 /*.fpuvs*/ + 1 * 12u + 0 * 4u) * movef);
                        pp_st_f32(m + 748 /*MODELDAT.UV*/ + 0 /*.fpuvs*/ + 1 * 12u + 1 * 4u, pp_ld_f32(m + 748 /*MODELDAT.UV*/ + 0 /*.fpuvs*/ + 1 * 12u + 1 * 4u) * movef);
                        pp_st_f32(m + 748 /*MODELDAT.UV*/ + 0 /*.fpuvs*/ + 1 * 12u + 2 * 4u, pp_ld_f32(m + 748 /*MODELDAT.UV*/ + 0 /*.fpuvs*/ + 1 * 12u + 2 * 4u) * movef);
                        movef = pp_call_f(0x8008B424u, "i", "vec3_inv_len", 1, pp_ai(m + 748 /*MODELDAT.UV*/ + 0 /*.fpuvs*/ + 2 * 12u));
                        pp_st_f32(m + 748 /*MODELDAT.UV*/ + 0 /*.fpuvs*/ + 2 * 12u + 0 * 4u, pp_ld_f32(m + 748 /*MODELDAT.UV*/ + 0 /*.fpuvs*/ + 2 * 12u + 0 * 4u) * movef);
                        pp_st_f32(m + 748 /*MODELDAT.UV*/ + 0 /*.fpuvs*/ + 2 * 12u + 1 * 4u, pp_ld_f32(m + 748 /*MODELDAT.UV*/ + 0 /*.fpuvs*/ + 2 * 12u + 1 * 4u) * movef);
                        pp_st_f32(m + 748 /*MODELDAT.UV*/ + 0 /*.fpuvs*/ + 2 * 12u + 2 * 4u, pp_ld_f32(m + 748 /*MODELDAT.UV*/ + 0 /*.fpuvs*/ + 2 * 12u + 2 * 4u) * movef);
                    }
            }
        pp_call_v(0x800A61B0u, "iii", "mat3_mul_vec3", 3, pp_ai(m + 544 /*MODELDAT.RWV*/), pp_ai(m + 64 /*MODELDAT.V*/), pp_ai(m + 748 /*MODELDAT.UV*/ + 0 /*.fpuvs*/ + 0 * 12u));
        pp_st_f32(_fp + 0 + 1 * 4u, 0.0f);
        for (i = 0; i < 4; i++)
            {
                movef = pp_ld_f32(m + 1500 /*MODELDAT.tpcomp*/ + (u32)i * 4u) - 0.5f;
                if (pp_ld_f32(_fp + 0 + 1 * 4u) < movef)
                    {
                        pp_st_f32(_fp + 0 + 1 * 4u, movef);
                        pp_st_f32(m + 1500 /*MODELDAT.tpcomp*/ + (u32)i * 4u, 0.5f);
                    }
            }
        if (pp_ld_f32(_fp + 0 + 1 * 4u) > 0.0f)
            {
                pp_st_f32(_fp + 0 + 0 * 4u, 0.0f);
                pp_st_f32(_fp + 0 + 2 * 4u, 0.0f);
                pp_call_v(0x8009E820u, "iii", "vec3_mul_mat3", 3, pp_ai(_fp + 0), pp_ai(_fp + 12), pp_ai(m + 748 /*MODELDAT.UV*/ + 0 /*.fpuvs*/ + 0 * 12u));
                pp_st_f32(m + 556 /*MODELDAT.RWR*/ + 0 * 4u, pp_ld_f32(_fp + 12 + 0 * 4u) + pp_ld_f32(m + 556 /*MODELDAT.RWR*/ + 0 * 4u));
                pp_st_f32(m + 556 /*MODELDAT.RWR*/ + 1 * 4u, pp_ld_f32(_fp + 12 + 1 * 4u) + pp_ld_f32(m + 556 /*MODELDAT.RWR*/ + 1 * 4u));
                pp_st_f32(m + 556 /*MODELDAT.RWR*/ + 2 * 4u, pp_ld_f32(_fp + 12 + 2 * 4u) + pp_ld_f32(m + 556 /*MODELDAT.RWR*/ + 2 * 4u));
            }
        for (i = 0; i < 4; i++)
            {
                rwp = m + 580 /*MODELDAT.TIRERWR*/ + (u32)i * 12u;
                bp = pp_ld_u32(m + 0 /*MODELDAT.car*/) + 112 /*.TIRER*/ + (u32)i * 12u;
                pp_st_f32(_fp + 0 + 0 * 4u, pp_ld_f32(bp + 0 * 4u));
                pp_st_f32(_fp + 0 + 1 * 4u, pp_ld_f32(bp + 1 * 4u) + pp_ld_f32(m + 1500 /*MODELDAT.tpcomp*/ + (u32)i * 4u));
                pp_st_f32(_fp + 0 + 2 * 4u, pp_ld_f32(bp + 2 * 4u));
                pp_call_v(0x8009E820u, "iii", "vec3_mul_mat3", 3, pp_ai(_fp + 0), pp_ai(rwp), pp_ai(m + 748 /*MODELDAT.UV*/ + 0 /*.fpuvs*/ + 0 * 12u));
                pp_st_f32(rwp + 0 * 4u, pp_ld_f32(rwp + 0 * 4u) + pp_ld_f32(m + 556 /*MODELDAT.RWR*/ + 0 * 4u));
                pp_st_f32(rwp + 1 * 4u, pp_ld_f32(rwp + 1 * 4u) + pp_ld_f32(m + 556 /*MODELDAT.RWR*/ + 1 * 4u));
                pp_st_f32(rwp + 2 * 4u, pp_ld_f32(rwp + 2 * 4u) + pp_ld_f32(m + 556 /*MODELDAT.RWR*/ + 2 * 4u));
            }
        for (i = 0; i < 4; i++)
            {
                bp = m + 244 /*MODELDAT.BODYR*/ + (u32)i * 12u;
                rwp = m + 628 /*MODELDAT.BODYRWR*/ + (u32)i * 12u;
                pp_call_v(0x8009E820u, "iii", "vec3_mul_mat3", 3, pp_ai(bp), pp_ai(rwp), pp_ai(m + 748 /*MODELDAT.UV*/ + 0 /*.fpuvs*/ + 0 * 12u));
                pp_st_f32(rwp + 0 * 4u, pp_ld_f32(rwp + 0 * 4u) + pp_ld_f32(m + 556 /*MODELDAT.RWR*/ + 0 * 4u));
                pp_st_f32(rwp + 1 * 4u, pp_ld_f32(rwp + 1 * 4u) + pp_ld_f32(m + 556 /*MODELDAT.RWR*/ + 1 * 4u));
                pp_st_f32(rwp + 2 * 4u, pp_ld_f32(rwp + 2 * 4u) + pp_ld_f32(m + 556 /*MODELDAT.RWR*/ + 2 * 4u));
            }
    }
}

PPRet pp_thunk_positions(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_positions(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_positions = { "positions", 0x800D0424u, "i", 'v', 32, pp_thunk_positions, 'g' };

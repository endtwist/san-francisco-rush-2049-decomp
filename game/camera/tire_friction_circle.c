/*
 * tire_friction_circle — computes the traction and side force of one tyre.
 *
 * Takes the car record, the tyre velocity vector, the normal force, the drive
 * torque, the tyre record and two output pointers. It updates the tyre's
 * angular velocity from the torque (with the brake, which is limited at zero),
 * limits the traction at the friction maximum (Cfmax times the normal force),
 * decides between rolling, wheel-spin and locked-wheel cases by comparing the
 * tyre's angular velocity with the road's (slip flag at tyre +88 takes values 0
 * to 30), and writes the longitudinal traction and the side force.
 *
 * ROM: 0x800BC2BC (2300 bytes)
 */
#include "pp_rt.h"

void pp_tire_friction_circle(u32 m, u32 tirev, f32 normalforce, f32 torque, u32 tire, u32 sfp, u32 trp);

/* tire_friction_circle @ 0x800BC2BC */
void pp_tire_friction_circle(u32 m, u32 tirev, f32 normalforce, f32 torque, u32 tire, u32 sfp, u32 trp)
{
    {
        f32 maxtraction;
        f32 maxtorque;
        f32 maxf;
        f32 Cfmax;
        f32 Afmax;
        f32 temp;
        f32 roadangvel;
        f32 ydot;
        f32 p;
        f32 k2;
        f32 k3;
        f32 l2;
        f32 l3;
        f32 patchvel;
        f32 patchspeed;
        f32 realtorque;
        f32 alpha;
        realtorque = torque;
        temp = pp_ld_f32(m + 1472 /*.mass*/) * pp_ld_f32(tire + 0 /*.tradius*/);
        pp_st_s8(tire + 88 /*.slipflag*/, 0);
        torque = (temp * torque) / (temp + (f32)1.0 / pp_ld_f32(tire + 20 /*.invmi*/));
        if (normalforce <= (f32)0)
            {
                pp_st_f32(trp, pp_st_f32(sfp, (f32)0));
                pp_st_s8(tire + 88 /*.slipflag*/, (s8)(pp_ld_s8(tire + 88 /*.slipflag*/) + 3));
                pp_st_f32(tire + 72 /*.angvel*/, pp_ld_f32(tire + 72 /*.angvel*/) + (realtorque * pp_ld_f32(tire + 20 /*.invmi*/)) * pp_ld_f32(m + 1588 /*.dt*/));
                if (pp_ld_f32(m + 980 /*.brake*/) > (f32)0)
                    {
                        pp_st_f32(tire + 72 /*.angvel*/, pp_ld_f32(tire + 72 /*.angvel*/) - ((pp_ld_f32(m + 980 /*.brake*/) * 1.0e3f) * pp_ld_f32(tire + 20 /*.invmi*/)) * pp_ld_f32(m + 1588 /*.dt*/));
                        if (pp_ld_f32(tire + 72 /*.angvel*/) < (f32)0)
                            pp_st_f32(tire + 72 /*.angvel*/, (f32)0);
                    }
                return;
            }
        maxtraction = pp_ld_f32(tire + 16 /*.Cfmax*/) * normalforce;
        maxtorque = maxtraction * pp_ld_f32(tire + 0 /*.tradius*/);
        roadangvel = pp_ld_f32(tirev + 2 * 4u) / pp_ld_f32(tire + 0 /*.tradius*/);
        if (pp_ld_f32(tire + 72 /*.angvel*/) > roadangvel)
            {
                pp_st_f32(tire + 76 /*.sliptorque*/, maxtorque);
                pp_st_f32(tire + 72 /*.angvel*/, pp_ld_f32(tire + 72 /*.angvel*/) + ((realtorque - pp_ld_f32(tire + 76 /*.sliptorque*/)) * pp_ld_f32(tire + 20 /*.invmi*/)) * pp_ld_f32(m + 1588 /*.dt*/));
                if (pp_ld_f32(tire + 72 /*.angvel*/) <= roadangvel)
                    {
                        pp_st_s8(tire + 88 /*.slipflag*/, 10);
                        pp_st_f32(tire + 72 /*.angvel*/, roadangvel);
                    }
                else
                    {
                        patchvel = pp_ld_f32(tirev + 2 * 4u) - pp_ld_f32(tire + 72 /*.angvel*/) * pp_ld_f32(tire + 0 /*.tradius*/);
                        patchspeed = sqrtf(patchvel * patchvel + pp_ld_f32(tirev + 0 * 4u) * pp_ld_f32(tirev + 0 * 4u));
                        if (patchspeed == (f32)0)
                            {
                                pp_st_f32(trp, maxtraction);
                                pp_st_f32(sfp, (f32)0);
                            }
                        else
                            {
                                pp_st_f32(trp, (-maxtraction * patchvel) / patchspeed);
                                pp_st_f32(sfp, (-maxtraction * pp_ld_f32(tirev + 0 * 4u)) / patchspeed);
                            }
                        pp_st_s8(tire + 88 /*.slipflag*/, 20);
                        return;
                    }
            }
        else
            if (pp_ld_f32(tire + 72 /*.angvel*/) < roadangvel)
                {
                    pp_st_f32(tire + 76 /*.sliptorque*/, -maxtorque);
                    if (pp_ld_f32(m + 980 /*.brake*/) > pp_ld_f32(0x80123E0Cu) && roadangvel > 5.0f)
                        pp_st_f32(tire + 72 /*.angvel*/, roadangvel - fabsf(pp_ld_f32(m + 944 /*.value944*/)) * (roadangvel - pp_ld_f32(tire + 72 /*.angvel*/)));
                    else
                        pp_st_f32(tire + 72 /*.angvel*/, pp_ld_f32(tire + 72 /*.angvel*/) + ((realtorque - pp_ld_f32(tire + 76 /*.sliptorque*/)) * pp_ld_f32(tire + 20 /*.invmi*/)) * pp_ld_f32(m + 1588 /*.dt*/));
                    if (pp_ld_f32(tire + 72 /*.angvel*/) >= roadangvel)
                        {
                            pp_st_f32(tire + 72 /*.angvel*/, roadangvel);
                            pp_st_s8(tire + 88 /*.slipflag*/, 30);
                        }
                    else
                        {
                            patchvel = pp_ld_f32(tirev + 2 * 4u) - pp_ld_f32(tire + 72 /*.angvel*/) * pp_ld_f32(tire + 0 /*.tradius*/);
                            patchspeed = sqrtf(patchvel * patchvel + pp_ld_f32(tirev + 0 * 4u) * pp_ld_f32(tirev + 0 * 4u));
                            if (patchspeed == (f32)0)
                                {
                                    pp_st_f32(trp, -maxtraction);
                                    pp_st_f32(sfp, (f32)0);
                                }
                            else
                                {
                                    pp_st_f32(trp, (-maxtraction * patchvel) / patchspeed);
                                    if (pp_ld_f32(m + 1008 /*.speed*/) > 2.0e1f)
                                        {
                                            patchspeed = sqrtf(pp_ld_f32(tirev + 2 * 4u) * pp_ld_f32(tirev + 2 * 4u) + pp_ld_f32(tirev + 0 * 4u) * pp_ld_f32(tirev + 0 * 4u));
                                            pp_st_f32(sfp, (-maxtraction * pp_ld_f32(tirev + 0 * 4u)) / (2.0f + patchspeed));
                                        }
                                    else
                                        pp_st_f32(sfp, (-maxtraction * pp_ld_f32(tirev + 0 * 4u)) / patchspeed);
                                }
                            pp_st_s8(tire + 88 /*.slipflag*/, 40);
                            return;
                        }
                }
        pp_st_f32(tire + 76 /*.sliptorque*/, (f32)0);
        if (torque != (f32)0)
            {
                if (torque >= maxtorque)
                    {
                        pp_st_f32(trp, maxtraction);
                        pp_st_f32(sfp, (f32)0);
                        pp_st_s8(tire + 88 /*.slipflag*/, (s8)(pp_ld_s8(tire + 88 /*.slipflag*/) + 4));
                        pp_st_f32(tire + 76 /*.sliptorque*/, maxtorque);
                        pp_st_f32(tire + 72 /*.angvel*/, pp_ld_f32(tire + 72 /*.angvel*/) + ((realtorque - pp_ld_f32(tire + 76 /*.sliptorque*/)) * pp_ld_f32(tire + 20 /*.invmi*/)) * pp_ld_f32(m + 1588 /*.dt*/));
                        return;
                    }
                if (torque <= -maxtorque)
                    {
                        pp_st_f32(trp, -maxtraction);
                        pp_st_f32(sfp, (f32)0);
                        pp_st_s8(tire + 88 /*.slipflag*/, (s8)(pp_ld_s8(tire + 88 /*.slipflag*/) + 5));
                        pp_st_f32(tire + 76 /*.sliptorque*/, -maxtorque);
                        pp_st_f32(tire + 72 /*.angvel*/, pp_ld_f32(tire + 72 /*.angvel*/) + ((realtorque - pp_ld_f32(tire + 76 /*.sliptorque*/)) * pp_ld_f32(tire + 20 /*.invmi*/)) * pp_ld_f32(m + 1588 /*.dt*/));
                        return;
                    }
                pp_st_f32(trp, torque / pp_ld_f32(tire + 0 /*.tradius*/));
                temp = pp_ld_f32(trp) / normalforce;
                Cfmax = sqrtf(pp_ld_f32(tire + 16 /*.Cfmax*/) * pp_ld_f32(tire + 16 /*.Cfmax*/) - temp * temp);
                k2 = (pp_ld_f32(tire + 32 /*.k1*/) * pp_ld_f32(tire + 32 /*.k1*/)) / ((f32)3 * Cfmax);
                k3 = ((pp_ld_f32(tire + 32 /*.k1*/) * pp_ld_f32(tire + 32 /*.k1*/)) * pp_ld_f32(tire + 32 /*.k1*/)) / (((f32)27 * Cfmax) * Cfmax);
                Afmax = ((f32)3 * Cfmax) / pp_ld_f32(tire + 32 /*.k1*/);
            }
        else
            {
                pp_st_f32(trp, (f32)0);
                k2 = pp_ld_f32(tire + 36 /*.k2*/);
                k3 = pp_ld_f32(tire + 40 /*.k3*/);
                Cfmax = pp_ld_f32(tire + 16 /*.Cfmax*/);
                Afmax = pp_ld_f32(tire + 28 /*.Afmax*/);
            }
        l2 = k2;
        l3 = k3;
        maxf = Cfmax * normalforce;
        alpha = pp_call_f(0x800BC21Cu, "i", "tire_slip_alpha_calc", 1, pp_ai(tirev));
        pp_st_f32(tire + 76 /*.sliptorque*/, (f32)0);
        if (alpha >= (f32)0)
            {
                if (alpha >= Afmax)
                    {
                        ydot = -pp_ld_f32(tirev + 0 * 4u);
                        pp_st_f32(tire + 68 /*.patchy*/, pp_ld_f32(tire + 68 /*.patchy*/) + ydot * pp_ld_f32(m + 1588 /*.dt*/));
                        pp_st_f32(sfp, pp_ld_f32(tire + 4 /*.springK*/) * pp_ld_f32(tire + 68 /*.patchy*/) + pp_ld_f32(tire + 8 /*.rubdamp*/) * ydot);
                        if (pp_ld_f32(sfp) < -maxf)
                            {
                                pp_st_f32(sfp, -maxf);
                                pp_st_f32(tire + 68 /*.patchy*/, pp_ld_f32(sfp) / pp_ld_f32(tire + 4 /*.springK*/));
                            }
                        pp_st_s8(tire + 88 /*.slipflag*/, (s8)(pp_ld_s8(tire + 88 /*.slipflag*/) + 6));
                        pp_st_f32(tire + 76 /*.sliptorque*/, pp_ld_f32(trp) * pp_ld_f32(tire + 0 /*.tradius*/));
                        pp_st_f32(tire + 72 /*.angvel*/, pp_ld_f32(tire + 72 /*.angvel*/) + ((realtorque - pp_ld_f32(tire + 76 /*.sliptorque*/)) * pp_ld_f32(tire + 20 /*.invmi*/)) * pp_ld_f32(m + 1588 /*.dt*/));
                        return;
                    }
                pp_st_s8(tire + 88 /*.slipflag*/, (s8)(pp_ld_s8(tire + 88 /*.slipflag*/) + 7));
                p = (pp_ld_f32(tirev + 2 * 4u) * pp_ld_f32(tire + 4 /*.springK*/)) / (normalforce * ((pp_ld_f32(tire + 32 /*.k1*/) - l2 * alpha) + (l3 * alpha) * alpha));
                if (p < (f32)0)
                    p = -p;
                if (p * pp_ld_f32(m + 1588 /*.dt*/) < (f32)0.5)
                    {
                        ydot = -p * pp_ld_f32(tire + 68 /*.patchy*/) - pp_ld_f32(tirev + 0 * 4u);
                        pp_st_f32(tire + 68 /*.patchy*/, pp_ld_f32(tire + 68 /*.patchy*/) + ydot * pp_ld_f32(m + 1588 /*.dt*/));
                        pp_st_f32(sfp, pp_ld_f32(tire + 4 /*.springK*/) * pp_ld_f32(tire + 68 /*.patchy*/) + pp_ld_f32(tire + 8 /*.rubdamp*/) * ydot);
                        pp_st_s8(tire + 88 /*.slipflag*/, (s8)(pp_ld_s8(tire + 88 /*.slipflag*/) + 100));
                    }
                else
                    {
                        pp_st_f32(sfp, -((pp_ld_f32(tire + 32 /*.k1*/) * alpha - (k2 * alpha) * alpha) + ((k3 * alpha) * alpha) * alpha) * normalforce);
                        pp_st_f32(tire + 68 /*.patchy*/, pp_ld_f32(sfp) / pp_ld_f32(tire + 4 /*.springK*/));
                        pp_st_s8(tire + 88 /*.slipflag*/, (s8)(pp_ld_s8(tire + 88 /*.slipflag*/) + 200));
                    }
            }
        else
            {
                if (alpha <= -Afmax)
                    {
                        ydot = -pp_ld_f32(tirev + 0 * 4u);
                        pp_st_f32(tire + 68 /*.patchy*/, pp_ld_f32(tire + 68 /*.patchy*/) + ydot * pp_ld_f32(m + 1588 /*.dt*/));
                        pp_st_f32(sfp, pp_ld_f32(tire + 4 /*.springK*/) * pp_ld_f32(tire + 68 /*.patchy*/) + pp_ld_f32(tire + 8 /*.rubdamp*/) * ydot);
                        if (pp_ld_f32(sfp) > maxf)
                            {
                                pp_st_f32(sfp, maxf);
                                pp_st_f32(tire + 68 /*.patchy*/, pp_ld_f32(sfp) / pp_ld_f32(tire + 4 /*.springK*/));
                            }
                        pp_st_s8(tire + 88 /*.slipflag*/, (s8)(pp_ld_s8(tire + 88 /*.slipflag*/) + 8));
                        pp_st_f32(tire + 76 /*.sliptorque*/, pp_ld_f32(trp) * pp_ld_f32(tire + 0 /*.tradius*/));
                        pp_st_f32(tire + 72 /*.angvel*/, pp_ld_f32(tire + 72 /*.angvel*/) + ((realtorque - pp_ld_f32(tire + 76 /*.sliptorque*/)) * pp_ld_f32(tire + 20 /*.invmi*/)) * pp_ld_f32(m + 1588 /*.dt*/));
                        return;
                    }
                pp_st_s8(tire + 88 /*.slipflag*/, (s8)(pp_ld_s8(tire + 88 /*.slipflag*/) + 9));
                p = (pp_ld_f32(tirev + 2 * 4u) * pp_ld_f32(tire + 4 /*.springK*/)) / (normalforce * ((pp_ld_f32(tire + 32 /*.k1*/) + l2 * alpha) + (l3 * alpha) * alpha));
                if (p < (f32)0)
                    p = -p;
                if (p * pp_ld_f32(m + 1588 /*.dt*/) < (f32)0.5)
                    {
                        ydot = -p * pp_ld_f32(tire + 68 /*.patchy*/) - pp_ld_f32(tirev + 0 * 4u);
                        pp_st_f32(tire + 68 /*.patchy*/, pp_ld_f32(tire + 68 /*.patchy*/) + ydot * pp_ld_f32(m + 1588 /*.dt*/));
                        pp_st_f32(sfp, pp_ld_f32(tire + 4 /*.springK*/) * pp_ld_f32(tire + 68 /*.patchy*/) + pp_ld_f32(tire + 8 /*.rubdamp*/) * ydot);
                        pp_st_s8(tire + 88 /*.slipflag*/, (s8)(pp_ld_s8(tire + 88 /*.slipflag*/) + 100));
                    }
                else
                    {
                        pp_st_f32(sfp, -((pp_ld_f32(tire + 32 /*.k1*/) * alpha + (k2 * alpha) * alpha) + ((k3 * alpha) * alpha) * alpha) * normalforce);
                        pp_st_f32(tire + 68 /*.patchy*/, pp_ld_f32(sfp) / pp_ld_f32(tire + 4 /*.springK*/));
                        pp_st_s8(tire + 88 /*.slipflag*/, (s8)(pp_ld_s8(tire + 88 /*.slipflag*/) + 200));
                    }
            }
    }
}

PPRet pp_thunk_tire_friction_circle(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_tire_friction_circle(a[0].v.i, a[1].v.i, a[2].v.f, a[3].v.f, a[4].v.i, a[5].v.i, a[6].v.i);
    return r;
}
const PPPortInfo pp_info_tire_friction_circle = { "tire_friction_circle", 0x800BC2BCu, "iiffiii", 'v', 32, pp_thunk_tire_friction_circle, 'g' };

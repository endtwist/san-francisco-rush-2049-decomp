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
 * Native: the car is a Car and the tire a tire index 0..3 (car_tire.h: the tire records are the members tire0_* .. tire3_*, including
 * angvel, sliptorque and slipflag), the tire velocity a pointer to three consecutive floats of the car (TIREV_*_x..z), the two results
 * floats the caller owns; the slip angle routine is a port reached through the registry with the vector's address; the brake threshold is
 * the word at 0x80123E0C. The tire record's address of the original is the car plus 0x430 + 92 * tire.
 *
 * ROM: 0x800BC2BC (2300 bytes)
 */
#include <math.h>
#include <stddef.h>
#include "pp_rt.h"
#include "rom_calls.h"
#undef tire_friction_circle   /* rom_calls.h names the callers' macro; this file defines the function */
#include "native/car_tire.h"
#include "native/types.h"
#include "native/nat.h"

/* the four tire velocity vectors of a car are twelve consecutive floats */
#define TIREV_AT(k, m) (offsetof(Car, m) == offsetof(Car, TIREV_0_x) + 4 * (k))
_Static_assert(TIREV_AT(1, TIREV_0_y_98) && TIREV_AT(2, TIREV_0_z) && TIREV_AT(3, TIREV_1_x_A0) && TIREV_AT(4, TIREV_1_y) && TIREV_AT(5, TIREV_1_z_A8) &&
               TIREV_AT(6, TIREV_2_x) && TIREV_AT(7, TIREV_2_y) && TIREV_AT(8, TIREV_2_z) && TIREV_AT(9, TIREV_3_x) && TIREV_AT(10, TIREV_3_y) &&
               TIREV_AT(11, TIREV_3_z), "the tire velocities are not twelve consecutive floats");

void tire_friction_circle(Car *m, const f32 *tirev, f32 normalforce, f32 torque, s32 tire_index, f32 *sfp, f32 *trp);

/* tire_friction_circle @ 0x800BC2BC */
void tire_friction_circle(Car *m, const f32 *tirev, f32 normalforce, f32 torque, s32 tire_index, f32 *sfp, f32 *trp)
{
    CarTireRef t = car_tire_ref(m, tire_index);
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
    temp = m->mass_scale * *t.tradius;
    *t.slipflag = 0;
    torque = (temp * torque) / (temp + (f32)1.0 / *t.invmi);
    if (normalforce <= (f32)0) {
        *trp = *sfp = (f32)0;
        *t.slipflag = (s8)(*t.slipflag + 3);
        *t.angvel = *t.angvel + (realtorque * *t.invmi) * m->dt_634_;
        if (m->brake_3D4 > (f32)0) {
            *t.angvel = *t.angvel - ((m->brake_3D4 * 1.0e3f) * *t.invmi) * m->dt_634_;
            if (*t.angvel < (f32)0)
                *t.angvel = (f32)0;
        }
        return;
    }
    maxtraction = *t.cfmax * normalforce;
    maxtorque = maxtraction * *t.tradius;
    roadangvel = tirev[2] / *t.tradius;
    if (*t.angvel > roadangvel) {
        *t.sliptorque = maxtorque;
        *t.angvel = *t.angvel + ((realtorque - *t.sliptorque) * *t.invmi) * m->dt_634_;
        if (*t.angvel <= roadangvel) {
            *t.slipflag = 10;
            *t.angvel = roadangvel;
        } else {
            patchvel = tirev[2] - *t.angvel * *t.tradius;
            patchspeed = sqrtf(patchvel * patchvel + tirev[0] * tirev[0]);
            if (patchspeed == (f32)0) {
                *trp = maxtraction;
                *sfp = (f32)0;
            } else {
                *trp = (-maxtraction * patchvel) / patchspeed;
                *sfp = (-maxtraction * tirev[0]) / patchspeed;
            }
            *t.slipflag = 20;
            return;
        }
    } else if (*t.angvel < roadangvel) {
        *t.sliptorque = -maxtorque;
        if (m->brake_3D4 > unk_80123E0C && roadangvel > 5.0f)
            *t.angvel = roadangvel - fabsf(m->steerangle) * (roadangvel - *t.angvel);
        else
            *t.angvel = *t.angvel + ((realtorque - *t.sliptorque) * *t.invmi) * m->dt_634_;
        if (*t.angvel >= roadangvel) {
            *t.angvel = roadangvel;
            *t.slipflag = 30;
        } else {
            patchvel = tirev[2] - *t.angvel * *t.tradius;
            patchspeed = sqrtf(patchvel * patchvel + tirev[0] * tirev[0]);
            if (patchspeed == (f32)0) {
                *trp = -maxtraction;
                *sfp = (f32)0;
            } else {
                *trp = (-maxtraction * patchvel) / patchspeed;
                if (m->magvel_3F0 > 2.0e1f) {
                    patchspeed = sqrtf(tirev[2] * tirev[2] + tirev[0] * tirev[0]);
                    *sfp = (-maxtraction * tirev[0]) / (2.0f + patchspeed);
                } else {
                    *sfp = (-maxtraction * tirev[0]) / patchspeed;
                }
            }
            *t.slipflag = 40;
            return;
        }
    }
    *t.sliptorque = (f32)0;
    if (torque != (f32)0) {
        if (torque >= maxtorque) {
            *trp = maxtraction;
            *sfp = (f32)0;
            *t.slipflag = (s8)(*t.slipflag + 4);
            *t.sliptorque = maxtorque;
            *t.angvel = *t.angvel + ((realtorque - *t.sliptorque) * *t.invmi) * m->dt_634_;
            return;
        }
        if (torque <= -maxtorque) {
            *trp = -maxtraction;
            *sfp = (f32)0;
            *t.slipflag = (s8)(*t.slipflag + 5);
            *t.sliptorque = -maxtorque;
            *t.angvel = *t.angvel + ((realtorque - *t.sliptorque) * *t.invmi) * m->dt_634_;
            return;
        }
        *trp = torque / *t.tradius;
        temp = *trp / normalforce;
        Cfmax = sqrtf(*t.cfmax * *t.cfmax - temp * temp);
        k2 = (*t.k1 * *t.k1) / ((f32)3 * Cfmax);
        k3 = ((*t.k1 * *t.k1) * *t.k1) / (((f32)27 * Cfmax) * Cfmax);
        Afmax = ((f32)3 * Cfmax) / *t.k1;
    } else {
        *trp = (f32)0;
        k2 = *t.k2;
        k3 = *t.k3;
        Cfmax = *t.cfmax;
        Afmax = *t.afmax;
    }
    l2 = k2;
    l3 = k3;
    maxf = Cfmax * normalforce;
    alpha = tire_slip_alpha_calc(nat_map_n64(tirev));
    *t.sliptorque = (f32)0;
    if (alpha >= (f32)0) {
        if (alpha >= Afmax) {
            ydot = -tirev[0];
            *t.patchy = *t.patchy + ydot * m->dt_634_;
            *sfp = *t.spring_k * *t.patchy + *t.rubdamp * ydot;
            if (*sfp < -maxf) {
                *sfp = -maxf;
                *t.patchy = *sfp / *t.spring_k;
            }
            *t.slipflag = (s8)(*t.slipflag + 6);
            *t.sliptorque = *trp * *t.tradius;
            *t.angvel = *t.angvel + ((realtorque - *t.sliptorque) * *t.invmi) * m->dt_634_;
            return;
        }
        *t.slipflag = (s8)(*t.slipflag + 7);
        p = (tirev[2] * *t.spring_k) / (normalforce * ((*t.k1 - l2 * alpha) + (l3 * alpha) * alpha));
        if (p < (f32)0)
            p = -p;
        if (p * m->dt_634_ < (f32)0.5) {
            ydot = -p * *t.patchy - tirev[0];
            *t.patchy = *t.patchy + ydot * m->dt_634_;
            *sfp = *t.spring_k * *t.patchy + *t.rubdamp * ydot;
            *t.slipflag = (s8)(*t.slipflag + 100);
        } else {
            *sfp = -((*t.k1 * alpha - (k2 * alpha) * alpha) + ((k3 * alpha) * alpha) * alpha) * normalforce;
            *t.patchy = *sfp / *t.spring_k;
            *t.slipflag = (s8)(*t.slipflag + 200);
        }
    } else {
        if (alpha <= -Afmax) {
            ydot = -tirev[0];
            *t.patchy = *t.patchy + ydot * m->dt_634_;
            *sfp = *t.spring_k * *t.patchy + *t.rubdamp * ydot;
            if (*sfp > maxf) {
                *sfp = maxf;
                *t.patchy = *sfp / *t.spring_k;
            }
            *t.slipflag = (s8)(*t.slipflag + 8);
            *t.sliptorque = *trp * *t.tradius;
            *t.angvel = *t.angvel + ((realtorque - *t.sliptorque) * *t.invmi) * m->dt_634_;
            return;
        }
        *t.slipflag = (s8)(*t.slipflag + 9);
        p = (tirev[2] * *t.spring_k) / (normalforce * ((*t.k1 + l2 * alpha) + (l3 * alpha) * alpha));
        if (p < (f32)0)
            p = -p;
        if (p * m->dt_634_ < (f32)0.5) {
            ydot = -p * *t.patchy - tirev[0];
            *t.patchy = *t.patchy + ydot * m->dt_634_;
            *sfp = *t.spring_k * *t.patchy + *t.rubdamp * ydot;
            *t.slipflag = (s8)(*t.slipflag + 100);
        } else {
            *sfp = -((*t.k1 * alpha + (k2 * alpha) * alpha) + ((k3 * alpha) * alpha) * alpha) * normalforce;
            *t.patchy = *sfp / *t.spring_k;
            *t.slipflag = (s8)(*t.slipflag + 200);
        }
    }
}

PPRet pp_thunk_tire_friction_circle(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    s32 tire;
    Car *m = (Car *)nat_map_host(a[0].v.i);
    Car *tire_car = car_tire_at(a[4].v.i, &tire);
    /* the two result words are the caller's frame (or model) words: work on copies and write them back */
    f32 sf = *(f32 *)nat_ptr(a[5].v.i);
    f32 tr = *(f32 *)nat_ptr(a[6].v.i);

    (void)tire_car;
    tire_friction_circle(m, (const f32 *)nat_map_host(a[1].v.i), a[2].v.f, a[3].v.f, tire, &sf, &tr);
    *(f32 *)nat_ptr(a[5].v.i) = sf;
    *(f32 *)nat_ptr(a[6].v.i) = tr;
    return r;
}
const PPPortInfo pp_info_tire_friction_circle = { "tire_friction_circle", 0x800BC2BCu, "iiffiii", 'v', 32, pp_thunk_tire_friction_circle, 'g' };

/*
 * tire_force_calc — computes the force one tyre applies to the car.
 *
 * From the suspension compression, the opposite side's compression (anti-roll
 * spring), the spring rate and the damping (compression or rebound depending on
 * the sign of the tyre's vertical speed) it forms the normal force, limits it
 * between 0 and the car weight, and calls tire_friction_circle for the traction and side
 * force. Those are scaled by surface and car tables (0x80111130, 0x80110F80),
 * with a different factor for the rear tyres, and rotated into the world with
 * vec3_mul_mat3 into forcevec. The tyre's sideforce (+80) and traction (+84)
 * are stored.
 *
 * Native: the car is a Car and the tyre a tire index 0..3 (car_tire.h), the tire velocity, the tire basis matrix (Car.tire_uv_*) and the
 * force vector (Car.TIREFORCE_*) are pointers to consecutive floats of the car, the two tables are the roots tire_scale and tire_gear_scale,
 * the results of tire_friction_circle and the vector handed to vec3_mul_mat3 are locals. Both callees are the native functions, called
 * directly in the end state; under the harness their registry calls are replayed and the results are the recorded ones (nat_stage.h; the
 * original's frame is 24 bytes: the two results at +0 and +4, the vector at +8). Rows are bounded: category < 6, transmission type < 7, gear < 6.
 *
 * ROM: 0x800BCBB8 (812 bytes)
 */
#include <stddef.h>
#include "native/car_tire.h"
#include "native/types.h"

/* the four tire basis matrices are 36 consecutive floats, the four force vectors twelve */
_Static_assert(offsetof(Car, tire_uv_35) - offsetof(Car, tire_uv_0) == 35 * sizeof(f32), "Car.tire_uv is not 36 consecutive floats");
_Static_assert(offsetof(Car, TIREFORCE_3_z) - offsetof(Car, TIREFORCE_0_x) == 11 * sizeof(f32), "Car.TIREFORCE is not 12 consecutive floats");

void tire_force_calc(Car *m, const f32 *tirev, const f32 *tireuvs, s32 tire_index, f32 torque, f32 *forcevec, f32 suscomp, f32 otsuscomp,
                     f32 springrate, f32 arspringrate, f32 cdamping, f32 rdamping, s32 poortract);
void (tire_friction_circle)(Car *m, const f32 *tirev, f32 normalforce, f32 torque, s32 tire_index, f32 *sfp, f32 *trp);
void (vec3_mul_mat3)(const f32 *vec, f32 *out, const f32 *mat);

/* the sideforce (n = 0) and traction (n = 1) words of tire t: members of the car, 92 bytes apart in the original */
static f32 *tire_result(Car *m, s32 t, s32 n)
{
    f32 *const all[4][2] = { { &m->tire0_sideforce, &m->tire0_traction }, { &m->tire1_sideforce, &m->tire1_traction },
                             { &m->tire2_sideforce, &m->tire2_traction }, { &m->tire3_sideforce, &m->tire3_traction } };

    return all[NAT_IDX(t, 4)][n];
}

void tire_force_calc(Car *m, const f32 *tirev, const f32 *tireuvs, s32 tire_index, f32 torque, f32 *forcevec, f32 suscomp, f32 otsuscomp,
                     f32 springrate, f32 arspringrate, f32 cdamping, f32 rdamping, s32 poortract)
{
    f32 sideforce;
    f32 traction;
    f32 vec[3];
    f32 normal;
    f32 damping;
    f32 arforce;

    if (suscomp > 0.0f && otsuscomp > 0.0f)
        arforce = (suscomp - otsuscomp) * arspringrate;
    else
        arforce = 0.0f;
    if (tirev[1] < 0.0f)
        damping = cdamping;
    else
        damping = rdamping;
    if (suscomp > 1.0e1f) {
        if (tirev[1] < 1.0f)
            vec[1] = (((1.0f - tirev[1]) * m->mass_scale) * -0.25f) * m->idt_638_;
        else
            vec[1] = (arforce + suscomp * springrate) - tirev[1] * damping;
    } else if (suscomp > 0.0f) {
        vec[1] = (arforce + suscomp * springrate) - tirev[1] * damping;
    } else {
        vec[1] = (f32)0;
    }
    vec[1] = vec[1] * (m->idt_638_ * (m->idt_638_ * tire_normal_dt_scale_a - tire_normal_dt_scale_b));
    normal = vec[1];
    if (normal < 0.0f) {
        normal = (f32)0;
        vec[1] = (f32)0;
    } else if (normal > m->mass) {
        normal = m->mass;
    }
    (tire_friction_circle)(m, tirev, normal, torque, tire_index, &sideforce, &traction);
    if (tire_index == 2 || tire_index == 3) {
        traction = traction * tire_scale[nat_idx(m->category, 6)].k[nat_idx(m->tune_type, 3)];
        traction = traction * (1.0f + (tire_gear_scale[nat_idx(m->transmission_type, 7)].k[nat_idx(m->gear, 6)] - (f32)1) * (1.0f - fabsf(m->steer)));
        traction = traction * m->params->rear_traction_mul;
        sideforce = sideforce * (m->rolling_resistance * (1.0f - m->params->rear_sideforce_cut * rear_sideforce_cut_scale));
        if (poortract)
            sideforce = sideforce * (cheat_super_tires == 2 ? poortract_sideforce_super_tires : m->torque_scale * poortract_sideforce_torque_gain + poortract_sideforce_base);
    }
    vec[2] = traction;
    vec[0] = sideforce;
    (vec3_mul_mat3)(vec, forcevec, tireuvs);
    *tire_result(m, tire_index, 0) = sideforce;
    *tire_result(m, tire_index, 1) = traction;
}

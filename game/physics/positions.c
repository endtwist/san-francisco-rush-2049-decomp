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
 * Native: the car is a Car (the 3-vectors are runs of consecutive floats, checked below), the tire corners are CarSpec.tire_pos_x /
 * tire_pos_y / tire_positions (z), the two vectors of the frame are locals; the callees (vec3_mul_mat3, mat3_mul_vec3, rotateuv,
 * vec3_inv_len, car_orientation_renormalize) are the native functions, called directly in the end state; under the harness their registry
 * calls are replayed and their effects applied (the original's frame is 72 bytes: the vectors at +0 and +12).
 *
 * ROM: 0x800D0424 (996 bytes)
 */
#include <stddef.h>
#include "pp_rt.h"
#include "rom_calls.h"
#undef positions   /* rom_calls.h names the callers' macro; this file defines the function */
#include "native/nat_idx.h"
#include "native/nat_stage.h"
#include "native/types.h"
#include "native/nat.h"

#define RUN(last, first, n) _Static_assert(offsetof(Car, last) - offsetof(Car, first) == ((n) - 1) * sizeof(f32), "Car." #first " is not " #n " consecutive floats")
RUN(UV_22_30C, UV_00_2EC, 9);
RUN(BODYR_3_z_120, BODYR_0_x, 12);
RUN(TIRERWR_3_z_270, TIRERWR_0_x, 12);
RUN(BODYRWR_3_z, BODYRWR_0_x, 12);
RUN(A_z_30, A_x_28, 3);
RUN(V_z_48, V_x_40, 3);
RUN(W_z, W_x, 3);
RUN(RWA_z, RWA_x, 3);
RUN(RWV_z_228, RWV_x_220, 3);
RUN(lastRWR_z_240, lastRWR_x_238, 3);

void positions(Car *m);
void (vec3_mul_mat3)(const f32 *vec, f32 *out, const f32 *mat);
void (mat3_mul_vec3)(const f32 *vec, f32 *out, const f32 *mat);
void pp_rotateuv(const f32 *angles, f32 *mat);
f32 pp_vec3_inv_len(const f32 *v);
void (car_orientation_renormalize)(Car *car);

/* positions @ 0x800D0424 */
void positions(Car *m)
{
    f32 *const uv = &m->UV_00_2EC;
    f32 *const rwr = m->RWR;
    f32 *const tirerwr = &m->TIRERWR_0_x;
    f32 *const bodyr = &m->BODYR_0_x;
    f32 *const bodyrwr = &m->BODYRWR_0_x;
    f32 *const tpcomp[4] = { &m->tpcomp_0, &m->tpcomp_1, &m->tpcomp_2, &m->tpcomp_3 };
    f32 *const rwv = &m->RWV_x_220;
    f32 u[3];    /* the frame's +0 vector */
    f32 t[3];    /* +12 */
    f32 movef;
    s32 i;

    m->lastRWR_x_238 = rwr[0], m->lastRWR_y = rwr[1], m->lastRWR_z_240 = rwr[2];
    NAT_CALL(vec3_mul_mat3(nat_map_n64(&m->A_x_28), nat_map_n64(&m->RWA_x), nat_map_n64(uv)),
             (vec3_mul_mat3)(&m->A_x_28, &m->RWA_x, uv));
    NAT_CALL(vec3_mul_mat3(nat_map_n64(&m->V_x_40), nat_map_n64(rwv), nat_map_n64(uv)),
             (vec3_mul_mat3)(&m->V_x_40, rwv, uv));
    u[0] = rwv[0] * m->dt_634_;
    u[1] = rwv[1] * m->dt_634_;
    u[2] = rwv[2] * m->dt_634_;
    rwr[0] = u[0] + rwr[0];
    rwr[1] = u[1] + rwr[1];
    rwr[2] = u[2] + rwr[2];
    u[0] = m->W_x * m->dt_634_;
    u[1] = m->W_y_50 * m->dt_634_;
    u[2] = m->W_z * m->dt_634_;
    if (game_mode == 4) {
        m->euler_sum[0] = u[0] + m->euler_sum[0];
        m->euler_sum[1] = u[1] + m->euler_sum[1];
        m->euler_sum[2] = u[2] + m->euler_sum[2];
    }
    NAT_STAGE_F32V(NAT_FRAME_ADDR(72, 0), u, 3);
    NAT_CALL(rotateuv(NAT_FRAME_ADDR(72, 0), nat_map_n64(uv)), pp_rotateuv(u, uv));
    if ((m->fastin_lasttime & 1023) == 1023) {
        if (cheats_801427A1.super_speed != 0) {
            NAT_CALL(car_orientation_renormalize(nat_map_n64(m)), (car_orientation_renormalize)(m));
        } else {
            for (i = 0; i < 3; i++) {
                NAT_CALL(movef = vec3_inv_len(nat_map_n64(&uv[i * 3])), movef = pp_vec3_inv_len(&uv[i * 3]));
                uv[i * 3 + 0] = uv[i * 3 + 0] * movef;
                uv[i * 3 + 1] = uv[i * 3 + 1] * movef;
                uv[i * 3 + 2] = uv[i * 3 + 2] * movef;
            }
        }
    }
    NAT_CALL(mat3_mul_vec3(nat_map_n64(rwv), nat_map_n64(&m->V_x_40), nat_map_n64(uv)),
             (mat3_mul_vec3)(rwv, &m->V_x_40, uv));
    u[1] = 0.0f;
    for (i = 0; i < 4; i++) {
        movef = *tpcomp[i] - 0.5f;
        if (u[1] < movef) {
            u[1] = movef;
            *tpcomp[i] = 0.5f;
        }
    }
    if (u[1] > 0.0f) {
        u[0] = 0.0f;
        u[2] = 0.0f;
        NAT_STAGE_F32V(NAT_FRAME_ADDR(72, 0), u, 3);
        NAT_CALL(vec3_mul_mat3(NAT_FRAME_ADDR(72, 0), NAT_FRAME_ADDR(72, 12), nat_map_n64(uv)),
                 (vec3_mul_mat3)(u, t, uv),
                 nat_local_f32v(NAT_FRAME_ADDR(72, 12), t, 3));
        rwr[0] = t[0] + rwr[0];
        rwr[1] = t[1] + rwr[1];
        rwr[2] = t[2] + rwr[2];
    }
    for (i = 0; i < 4; i++) {
        f32 *rwp = &tirerwr[i * 3];

        u[0] = m->tires->tire_pos_x[i];
        u[1] = m->tires->tire_pos_y[i] + *tpcomp[i];
        u[2] = m->tires->tire_positions[i];
        NAT_STAGE_F32V(NAT_FRAME_ADDR(72, 0), u, 3);
        NAT_CALL(vec3_mul_mat3(NAT_FRAME_ADDR(72, 0), nat_map_n64(rwp), nat_map_n64(uv)),
                 (vec3_mul_mat3)(u, rwp, uv));
        rwp[0] = rwp[0] + rwr[0];
        rwp[1] = rwp[1] + rwr[1];
        rwp[2] = rwp[2] + rwr[2];
    }
    for (i = 0; i < 4; i++) {
        f32 *bp = &bodyr[i * 3];
        f32 *rwp = &bodyrwr[i * 3];

        NAT_CALL(vec3_mul_mat3(nat_map_n64(bp), nat_map_n64(rwp), nat_map_n64(uv)),
                 (vec3_mul_mat3)(bp, rwp, uv));
        rwp[0] = rwp[0] + rwr[0];
        rwp[1] = rwp[1] + rwr[1];
        rwp[2] = rwp[2] + rwr[2];
    }
}

PPRet pp_thunk_positions(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    positions((Car *)nat_ptr(a[0].v.i));
    return r;
}
const PPPortInfo pp_info_positions = { "positions", 0x800D0424u, "i", 'v', 32, pp_thunk_positions, 'g' };

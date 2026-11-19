/*
 * car_integrate — car position and orientation integrator on the host car
 * struct.
 *
 * Saves the position, converts local vectors to world (M is the 3x3
 * orientation, column-major), advances the position by world velocity * dt
 * and rotates M by the body angular velocity * dt (also accumulating euler
 * angles when the mode word 0x8014A110 is 4). When the low 10 bits of the
 * flags (+0x710) are all set, the matrix is either reset (0x801427A1 set)
 * or its columns renormalised. The body velocity is re-derived from the
 * world velocity, the four suspension values (+0x5DC..) are clamped to
 * 0.5 with a running-max rule (only a value that raises the maximum is
 * clamped) and the excess lifts the position along the car's up axis.
 * Finally the two sets of four contact points are rebuilt in world space.
 * Local +z is the car's forward direction.
 *
 * ROM: 0x800D0424 (996 bytes)
 */
#include <math.h>
#include "car_physics.h"  /* shared ROM-offset Car struct */

extern void host_mat3_mul_vec3(Vec3* out, const Vec3* v, const float* M); /* 0x8009E820 */
extern float vec3_inv_len(const Vec3* v);                              /* 0x8008B424 */
extern void car_rotate_euler(const Vec3* d, float* M);                /* 0x800D03DC */
extern void car_vel_remap(const Vec3* vw, Vec3* vl, const float* M);  /* 0x800A61B0 */
extern void car_flag_reset(Car* c);                                   /* 0x800CF290 */

#define gTrackDataA_word0 gc_r32(0x8014A110u)    /* game mode word, read from the mirror */
#define gReinitFlag       gc_rs8(0x801427A1u)    /* lb 0x801427A1 */

/* Notes on the ROM code 0x800D0424..0x800D07FC:
 *   - 0x800A61B0 is velLocal = M^T * velWorld (transpose), not M * velLocal;
 *   - timer correction adds M * (0, maxExcess, 0), not M * posDelta (the ROM
 *     reuses the stack temp: x,z zeroed, y = running max);
 *   - contact set 1 source rows are type+0x70+i*0xC (car->typeAddr table),
 *     not car+0x34;
 *   - the stack temp holds posDelta, then angDelta, then the timer max, as in
 *     the ROM. */
void car_integrate(Car* car)   /* 0x800D0424 */
{
    Vec3 t;                                           /* sp+0xA4 */
    Vec3 corr;                                        /* sp+0x98 */
    float maxExcess;
    const char* type;

    car->prevPos = car->pos;                          /* 0x800D0448 */
    host_mat3_mul_vec3(&car->worldVecA, &car->localVecA, car->M);
    host_mat3_mul_vec3(&car->velWorld,  &car->velLocal,  car->M);

    t.x = car->velWorld.x * car->dt;
    t.y = car->velWorld.y * car->dt;
    t.z = car->velWorld.z * car->dt;
    car->pos.x = car->pos.x + t.x;                    /* 0x800D04E4 */
    car->pos.y = car->pos.y + t.y;                    /* 0x800D04F8 */
    car->pos.z = car->pos.z + t.z;                    /* 0x800D0508 */

    t.x = car->angVelLocal.x * car->dt;
    t.y = car->angVelLocal.y * car->dt;
    t.z = car->angVelLocal.z * car->dt;
    if (gTrackDataA_word0 == 4) {
        car->euler.x = car->euler.x + t.x;
        car->euler.y = car->euler.y + t.y;
        car->euler.z = car->euler.z + t.z;
    }
    car_rotate_euler(&t, car->M);                     /* 0x800D0568 */

    if ((car->flags710 & 0x3FF) == 0x3FF) {
        if (gReinitFlag != 0) {
            car_flag_reset(car);                      /* 0x800D0594 */
        } else {
            for (int c = 0; c < 3; c++) {
                float il = vec3_inv_len((Vec3*)(car->M + 3 * c));
                car->M[3 * c + 0] = car->M[3 * c + 0] * il;
                car->M[3 * c + 1] = car->M[3 * c + 1] * il;
                car->M[3 * c + 2] = car->M[3 * c + 2] * il;
            }
        }
    }
    car_vel_remap(&car->velWorld, &car->velLocal, car->M);   /* 0x800D0640 */

    /* 4 "timers" (+0x5DC..+0x5E8 = suspA[0..3]): running-max clamp (ROM
     * quirk: only a timer that raises the running max is clamped to 0.5).
     * The ROM loop 0x800D0660..0x800D068C runs v0 = 0,4,8,12 (slti v0,0x10
     * after v0 += 4): FOUR passes, one lwc1 0x5DC(s1) each, s1 += 4. */
    maxExcess = 0.0f;
    for (int i = 0; i < 4; i++) {
        float e = car->timers[i] - 0.5f;
        if (maxExcess < e) {
            maxExcess = e;
            car->timers[i] = 0.5f;
        }
    }
    if (0.0f < maxExcess) {
        t.x = 0.0f; t.y = maxExcess; t.z = 0.0f;
        host_mat3_mul_vec3(&corr, &t, car->M);             /* 0x800D06B4 */
        car->pos.x = car->pos.x + corr.x;
        car->pos.y = car->pos.y + corr.y;
        car->pos.z = car->pos.z + corr.z;
    }

    type = CAR_TYPE(car);                             /* lw t0, 0(s4) */
    for (int i = 0; i < 4; i++) {
        const float* src = (const float*)(type + 0x70 + i * 0xC);
        t.x = src[0];
        t.y = car->timers[i] + src[1];
        t.z = src[2];
        host_mat3_mul_vec3(&car->contactsWorld1[i], &t, car->M);
        car->contactsWorld1[i].x = car->pos.x + car->contactsWorld1[i].x;
        car->contactsWorld1[i].y = car->pos.y + car->contactsWorld1[i].y;
        car->contactsWorld1[i].z = car->pos.z + car->contactsWorld1[i].z;
    }
    for (int i = 0; i < 4; i++) {
        host_mat3_mul_vec3(&car->contactsWorld2[i], &car->contactsLocal2[i], car->M);
        car->contactsWorld2[i].x = car->pos.x + car->contactsWorld2[i].x;
        car->contactsWorld2[i].y = car->pos.y + car->contactsWorld2[i].y;
        car->contactsWorld2[i].z = car->pos.z + car->contactsWorld2[i].z;
    }
}


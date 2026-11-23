/*
 * update_rear_camera — computes the chase camera's rear offset.
 *
 * For a car, a rear distance ab and a height AB it rotates the offset into the car's frame and blends it with the car's velocity direction
 * according to speed (the full velocity effect below 100). It writes the offset into camoff and a blend factor into rear_view_blend[player].
 * The car is a CarData; its velocity, matrix and V_A4 members are used, the three vectors are locals and camoff points to three floats. The camera
 * files call a private copy of this function.
 *
 * ROM: 0x800E92C8 (788 bytes)
 */
#include <stddef.h>
#include "native/nat_idx.h"
#include "native/types.h"

/* V_A4[1] and V_A4[2] are two consecutive words of the car record */
_Static_assert(offsetof(CarData, V) + sizeof(f32) == 168, "CarData.V_A4 is not at +164");

void update_rear_camera(const CarData *car, f32 ab, f32 AB, f32 *camoff);
void vec3_mul_mat3(const f32 *vec, f32 *out, const f32 *mat);
void mat3_mul_vec3(const f32 *vec, f32 *out, const f32 *mat);
void interpolate(const f32 *a, const f32 *b, s16 n, f32 lo, f32 hi, f32 t, f32 *out);

void update_rear_camera(const CarData *car, f32 ab, f32 AB, f32 *camoff)
{
    f32 u[3];
    f32 v[3];
    f32 w[3] = { 0 };
    f32 A;
    f32 a;
    f32 B;
    f32 b;
    f32 fact;
    f32 magvel;
    s32 pl;

    pl = car->view_slot;
    if (car->render_state == 8)
        magvel = 0.0f;
    else
        magvel = sqrtf(car->vel[0] * car->vel[0] + car->vel[2] * car->vel[2]);
    if (magvel <= 100.0f) {
        u[0] = 0.0f;
        u[1] = AB;
        u[2] = -ab;
        if (car->render_state == 8) {
            w[0] = u[0];
            w[1] = u[1];
            w[2] = u[2];
        } else {
            vec3_mul_mat3(u, w, car->matrix);
        }
        w[1] = fabsf(w[1]);
    }
    if (magvel > 1.0f) {
        if (car->render_state == 4) {
            u[0] = car->V[2];
            u[1] = car->V[1];
            u[2] = 0.0f;
            vec3_mul_mat3(u, v, car->matrix);
            v[0] = -v[0];
            v[2] = -v[2];
        } else {
            v[0] = car->vel[0];
            v[1] = car->vel[1];
            v[2] = car->vel[2];
            if (ab < 0.0f)
                v[1] = -v[1];
            mat3_mul_vec3(v, u, car->matrix);
            u[2] = fabsf(u[2]);
            vec3_mul_mat3(u, v, car->matrix);
            v[0] = -v[0];
            v[2] = -v[2];
        }
        fact = ab / magvel;
        v[0] = v[0] * fact;
        v[1] = v[1] * fact;
        v[2] = v[2] * fact;
        a = v[1];
        b = sqrtf(v[0] * v[0] + v[2] * v[2]);
        if (b > 0.001f) {
            A = (-a * AB) / ab;
            fact = (b - A) / b;
            v[0] = v[0] * fact;
            v[2] = v[2] * fact;
        }
        B = (b * AB) / ab;
        v[1] = fabsf(B - v[1]);
        if (magvel < 100.0f) {
            interpolate(w, v, 3, 1.0f, 100.0f, magvel, v);
        }
    } else {
        v[0] = w[0];
        v[1] = w[1];
        v[2] = w[2];
    }
    if (car->render_state == 8)
        rear_view_blend[NAT_IDX(pl, 5)].blend = 0.0f;
    else if (car->render_state == 4)
        rear_view_blend[NAT_IDX(pl, 5)].blend = 1.0f - magvel / 100.0f;
    else if (magvel < 100.0f)
        rear_view_blend[NAT_IDX(pl, 5)].blend = 1.0f - magvel * 0.01f;
    else
        rear_view_blend[NAT_IDX(pl, 5)].blend = 0.0f;
    camoff[0] = v[0];
    camoff[1] = v[1];
    camoff[2] = v[2];
}

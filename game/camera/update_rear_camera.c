/*
 * update_rear_camera — computes the chase camera's rear offset.
 *
 * For a car, a rear distance ab and a height AB it rotates the offset into the
 * car's frame and blends it with the car's velocity direction according to speed
 * (the full velocity effect below 100). It writes the offset into camoff and a
 * blend factor into 0x80152720[player].
 *
 * Native: the car is a CarData (game_car[]); its velocity dir_14, its matrix and V_A4 (the words at +168 and +172) are members, the three
 * vectors are locals and camoff a pointer to three floats. The callees (vec3_mul_mat3, mat3_mul_vec3, interpolate) are the native
 * functions, called directly in the end state; under the harness their registry calls are replayed and the results are the recorded ones
 * (nat_stage.h; the original's frame is 80 bytes: the vectors at +0, +12 and +24). No session calls this function through the registry
 * (the camera files call a private copy), so its evidence is targeted cases.
 *
 * ROM: 0x800E92C8 (788 bytes)
 */
#include <math.h>
#include <stddef.h>
#include "pp_rt.h"
#include "rom_calls.h"
#undef update_rear_camera   /* rom_calls.h names the callers' macro; this file defines the function */
#include "native/nat_idx.h"
#include "native/nat_stage.h"
#include "native/nat_thunk.h"
#include "native/types.h"
#include "native/nat.h"

/* V_A4[1] and V_A4[2] are the words at +168 and +172 of the car record */
_Static_assert(offsetof(CarData, V_A4) + sizeof(f32) == 168, "CarData.V_A4 is not at +164");

void update_rear_camera(const CarData *car, f32 ab, f32 AB, f32 *camoff);
void (vec3_mul_mat3)(const f32 *vec, f32 *out, const f32 *mat);
void (mat3_mul_vec3)(const f32 *vec, f32 *out, const f32 *mat);
void (interpolate)(const f32 *a, const f32 *b, s16 n, f32 lo, f32 hi, f32 t, f32 *out);

/* update_rear_camera @ 0x800E92C8 */
void update_rear_camera(const CarData *car, f32 ab, f32 AB, f32 *camoff)
{
    f32 u[3];             /* the frame's +0 vector */
    f32 v[3];             /* +12 */
    f32 w[3] = { 0 };     /* +24 */
    f32 A;
    f32 a;
    f32 B;
    f32 b;
    f32 fact;
    f32 magvel;
    s32 pl;

    pl = car->slot_35C;
    if (car->render_state == 8)
        magvel = (f32)0;
    else
        magvel = sqrtf(car->dir_14[0] * car->dir_14[0] + car->dir_14[2] * car->dir_14[2]);
    if (magvel <= 1.0e2f) {
        u[0] = 0.0f;
        u[1] = AB;
        u[2] = -ab;
        if (car->render_state == 8) {
            w[0] = u[0];
            w[1] = u[1];
            w[2] = u[2];
        } else {
            NAT_STAGE_F32V(NAT_FRAME_ADDR(80, 0), u, 3);
            NAT_CALL(vec3_mul_mat3(NAT_FRAME_ADDR(80, 0), NAT_FRAME_ADDR(80, 24), nat_map_n64(car->matrix)),
                     (vec3_mul_mat3)(u, w, car->matrix),
                     nat_local_f32v(NAT_FRAME_ADDR(80, 24), w, 3));
        }
        w[1] = fabsf(w[1]);
    }
    if (magvel > (f32)1) {
        if (car->render_state == 4) {
            u[0] = car->V_A4[2];
            u[1] = car->V_A4[1];
            u[2] = 0.0f;
            NAT_STAGE_F32V(NAT_FRAME_ADDR(80, 0), u, 3);
            NAT_CALL(vec3_mul_mat3(NAT_FRAME_ADDR(80, 0), NAT_FRAME_ADDR(80, 12), nat_map_n64(car->matrix)),
                     (vec3_mul_mat3)(u, v, car->matrix),
                     nat_local_f32v(NAT_FRAME_ADDR(80, 12), v, 3));
            v[0] = -v[0];
            v[2] = -v[2];
        } else {
            v[0] = car->dir_14[0];
            v[1] = car->dir_14[1];
            v[2] = car->dir_14[2];
            if (ab < (f32)0)
                v[1] = -v[1];
            NAT_STAGE_F32V(NAT_FRAME_ADDR(80, 12), v, 3);
            NAT_CALL(mat3_mul_vec3(NAT_FRAME_ADDR(80, 12), NAT_FRAME_ADDR(80, 0), nat_map_n64(car->matrix)),
                     (mat3_mul_vec3)(v, u, car->matrix),
                     nat_local_f32v(NAT_FRAME_ADDR(80, 0), u, 3));
            u[2] = fabsf(u[2]);
            NAT_STAGE_F32V(NAT_FRAME_ADDR(80, 0), u, 3);
            NAT_CALL(vec3_mul_mat3(NAT_FRAME_ADDR(80, 0), NAT_FRAME_ADDR(80, 12), nat_map_n64(car->matrix)),
                     (vec3_mul_mat3)(u, v, car->matrix),
                     nat_local_f32v(NAT_FRAME_ADDR(80, 12), v, 3));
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
        if (magvel < 1.0e2f) {
            NAT_STAGE_F32V(NAT_FRAME_ADDR(80, 24), w, 3);
            NAT_STAGE_F32V(NAT_FRAME_ADDR(80, 12), v, 3);
            NAT_CALL(interpolate(NAT_FRAME_ADDR(80, 24), NAT_FRAME_ADDR(80, 12), 3, (f32)1, 1.0e2f, magvel, NAT_FRAME_ADDR(80, 12)),
                     (interpolate)(w, v, 3, (f32)1, 1.0e2f, magvel, v),
                     nat_local_f32v(NAT_FRAME_ADDR(80, 12), v, 3));
        }
    } else {
        v[0] = w[0];
        v[1] = w[1];
        v[2] = w[2];
    }
    if (car->render_state == 8)
        rear_view_blend[NAT_IDX(pl, 5)].blend = 0.0f;
    else if (car->render_state == 4)
        rear_view_blend[NAT_IDX(pl, 5)].blend = 1.0f - magvel / 1.0e2f;
    else if (magvel < 1.0e2f)
        rear_view_blend[NAT_IDX(pl, 5)].blend = 1.0f - magvel * 0.01f;
    else
        rear_view_blend[NAT_IDX(pl, 5)].blend = 0.0f;
    camoff[0] = v[0];
    camoff[1] = v[1];
    camoff[2] = v[2];
}

PPRet pp_thunk_update_rear_camera(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    f32 camoff[3];

    for (int i = 0; i < 3; i++)
        camoff[i] = nt_rdf(a[3].v.i + 4u * (u32)i);
    update_rear_camera((const CarData *)nat_ptr(a[0].v.i), a[1].v.f, a[2].v.f, camoff);
    for (int i = 0; i < 3; i++)
        nt_wrf(a[3].v.i + 4u * (u32)i, camoff[i]);
    return r;
}
const PPPortInfo pp_info_update_rear_camera = { "update_rear_camera", 0x800E92C8u, "iffi", 'v', 32, pp_thunk_update_rear_camera, 'g' };

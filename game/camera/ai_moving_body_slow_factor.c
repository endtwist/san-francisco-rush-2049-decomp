/*
 * ai_moving_body_slow_factor — lowers a factor when objects lie in front of a car.
 *
 * For each body of the moving-collision table (movcoll_body_count entries, the last one left out) it takes the vector from the car's
 * reckoned position to the body, rotates it into the car's reckoned frame, and skips the body unless it is ahead (z between 0 and
 * 225) and within 14 sideways. A z under 125 gives 0.75, up to 225 a value rising from 0.75 to 1.0 (z-dependent), and the smallest
 * value is stored in *out.
 *
 * Native: the bodies are MovcollBody entries behind movcoll_bodies (physics/movcoll_native.h), the car is a Car, the two vectors are locals; the
 * callee mat3_mul_vec3 is the native function (a direct call; under the harness its registry call is replayed and the result is the
 * recorded one: nat_stage.h, the original's frame is 24 bytes: the offset vector at +0, the rotated one at +12).
 *
 * ROM: 0x800BEE2C (496 bytes)
 */
#include "pp_rt.h"
#include "rom_calls.h"
#undef ai_moving_body_slow_factor   /* rom_calls.h names the callers' macro; this file defines the function */
#include "native/types.h"
#include "native/nat.h"
#include "physics/movcoll_native.h"
#include "native/nat_stage.h"
#include "native/nat_thunk.h"

void ai_moving_body_slow_factor(const Car *car, f32 *out);
void (mat3_mul_vec3)(const f32 *vec, f32 *out, const f32 *mat);

/* the reckoned orientation of a car is nine consecutive floats (Car.reckon_UV_00 .. reckon_UV_22) */
_Static_assert(offsetof(Car, reckon_UV_22) - offsetof(Car, reckon_UV_00) == 8 * sizeof(f32), "Car.reckon_UV is one 3x3 matrix");

/* ai_moving_body_slow_factor @ 0x800BEE2C */
void ai_moving_body_slow_factor(const Car *car, f32 *out)
{
    s32 i;
    f32 delta[3];
    f32 local[3];
    f32 val;

    if (movcoll_body_count == 0)
        return;
    for (i = 0; i < movcoll_body_count - 1; i++) {
        const MovcollBody *body = movcoll_body(i);

        delta[0] = body->pos[0] - car->reckonRWR[0];
        delta[1] = body->pos[1] - car->reckonRWR[1];
        delta[2] = body->pos[2] - car->reckonRWR[2];
        NAT_STAGE_F32V(NAT_FRAME_ADDR(24, 0), delta, 3);
        NAT_CALL(mat3_mul_vec3(NAT_FRAME_ADDR(24, 0), NAT_FRAME_ADDR(24, 12), nat_map_n64(&car->reckon_UV_00)),
                 (mat3_mul_vec3)(delta, local, &car->reckon_UV_00),
                 nat_local_f32v(NAT_FRAME_ADDR(24, 12), local, 3));
        if (local[2] < 0.0f)
            continue;
        if (local[2] > 225.0f)
            continue;
        if (fabsf(local[0]) > 14.0f)
            continue;
        if (local[2] < 125.0f)
            val = 0.75f;
        else if (local[2] < 225.0f)
            val = 1.0f - (225.0f - local[2]) * 0.0025f;
        else
            val = (f32)1;
        if (val < *out)
            *out = val;
    }
}

PPRet pp_thunk_ai_moving_body_slow_factor(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    f32 out = nt_rdf(a[1].v.i);
    ai_moving_body_slow_factor((const Car *)nat_ptr(a[0].v.i), &out);
    nt_wrf(a[1].v.i, out);
    return r;
}
const PPPortInfo pp_info_ai_moving_body_slow_factor = { "ai_moving_body_slow_factor", 0x800BEE2Cu, "ii", 'v', 32, pp_thunk_ai_moving_body_slow_factor, 'g' };

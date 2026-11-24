/*
 * ai_moving_body_slow_factor — lowers a factor when objects lie in front of a car.
 *
 * For each body of the moving-collision table (movcoll_body_count entries, the last one left out: the walk ends at the table address plus (count - 1) * 64
 * in 32-bit arithmetic, so a count of 2^26 or more wraps) it takes the vector from the car's reckoned
 * position to the body, rotates it into the car's reckoned frame (Car.reckon_UV), and skips the body unless it is ahead (z between 0 and 225) and
 * within 14 sideways. A z under 125 gives 0.75, up to 225 a value rising from 0.75 to 1.0, and the smallest value is stored in *out.
 *
 * ROM: 0x800BEE2C (496 bytes)
 */
#include "native/types.h"
#include "physics/movcoll_native.h"

void mat3_mul_vec3(const f32 *vec, f32 *out, const f32 *mat);

/* the reckoned orientation of a car is nine consecutive floats (Car.reckon_UV_00 .. reckon_UV_22) */
_Static_assert(offsetof(Car, reckon_UV_22) - offsetof(Car, reckon_UV_00) == 8 * sizeof(f32), "Car.reckon_UV is one 3x3 matrix");

void ai_moving_body_slow_factor(const Car *car, f32 *out)
{
    u32 base;
    u32 end;
    u32 p;
    f32 delta[3];
    f32 local[3];
    f32 val;

    if (movcoll_body_count == 0)
        return;
    base = movcoll_bodies != NULL ? nat_map_n64(movcoll_bodies) : 0u;
    end = base + (u32)(movcoll_body_count - 1) * 64u;
    for (p = base; p < end; p += 64u) {
        const MovcollBody *body = movcoll_body((s32)((p - base) / 64u));

        delta[0] = body->pos[0] - car->reckonRWR[0];
        delta[1] = body->pos[1] - car->reckonRWR[1];
        delta[2] = body->pos[2] - car->reckonRWR[2];
        mat3_mul_vec3(delta, local, &car->reckon_UV_00);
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
            val = 1.0f;
        if (val < *out)
            *out = val;
    }
}

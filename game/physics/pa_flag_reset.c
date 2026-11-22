/*
 * car_orientation_renormalize (car_orientation_renormalize) — re-normalises the car's rotation matrix.
 *
 * For each of the three rows of the car's orientation matrix, scales the row by 1/|row| times a constant (three factors at
 * 0x80124118, each 1.00025f: slightly above 1). Called by the integrator and by init_road.
 *
 * dc-const: 80124118=3F800831,8012411C=3F800831,80124120=3F800831   (the rodata words compiled in)
 *
 * ROM: 0x800CF290 (228 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "rom_calls.h"
#undef car_orientation_renormalize   /* rom_calls.h: the registry call macro of this function */
#undef vec3_inv_len

void car_orientation_renormalize(Car *car);
f32 pp_vec3_inv_len(const f32 *v);

#define K_RENORM 0x1.001062p+0f   /* 0x80124118, 0x8012411C, 0x80124120: the same word */

void car_orientation_renormalize(Car *car)
{
    f32 *rows[3][3] = {
        { &car->UV_00_2EC, &car->UV_01, &car->UV_02_2F4 },
        { &car->UV_10, &car->UV_11_2FC, &car->UV_12 },
        { &car->UV_20_304, &car->UV_21, &car->UV_22_30C },
    };
    int i;

    for (i = 0; i < 3; i++) {
        f32 k = pp_vec3_inv_len(rows[i][0]) * K_RENORM;
        *rows[i][0] = *rows[i][0] * k;
        *rows[i][1] = *rows[i][1] * k;
        *rows[i][2] = *rows[i][2] * k;
    }
}

PPRet pp_thunk_car_orientation_renormalize(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    car_orientation_renormalize((Car *)nat_ptr(a[0].v.i));
    return r;
}
const PPPortInfo pp_info_car_orientation_renormalize = { "car_orientation_renormalize", 0x800CF290u, "i", 'v', 32, pp_thunk_car_orientation_renormalize, 'h' };

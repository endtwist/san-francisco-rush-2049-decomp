/*
 * car_orientation_renormalize -- re-normalises the car's rotation matrix.
 *
 * For each of the three rows of the car's orientation matrix, scales the row by 1/|row| times a constant (three factors, each 1.00025f: slightly
 * above 1). Called by the integrator and by init_road.
 *
 * ROM: 0x800CF290
 */
#include "native/types.h"

void car_orientation_renormalize(Car *car);
f32 pp_vec3_inv_len(const f32 *v);

#define K_RENORM 0x1.001062p+0f   /* the renormalisation factor of all three rows */

void car_orientation_renormalize(Car *car)
{
    f32 *rows[3][3] = {
        { &car->UV_00, &car->UV_01, &car->UV_02 },
        { &car->UV_10, &car->UV_11, &car->UV_12 },
        { &car->UV_20, &car->UV_21, &car->UV_22 },
    };
    int i;

    for (i = 0; i < 3; i++) {
        f32 k = pp_vec3_inv_len(rows[i][0]) * K_RENORM;
        *rows[i][0] = *rows[i][0] * k;
        *rows[i][1] = *rows[i][1] * k;
        *rows[i][2] = *rows[i][2] * k;
    }
}

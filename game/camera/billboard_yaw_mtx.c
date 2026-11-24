/*
 * billboard_yaw_mtx — builds a rotation about y that faces the camera.
 *
 * Takes elements 2 and 10 of the view matrix look_mtx, normalises them (using (0, 1) when their length is under billboard_yaw_min_len) and writes
 * a matrix whose rows are (-b, 0, a), (0, 1, 0) and (-a, 0, -b) into the output (the caller passes billboard_mtx).
 *
 * ROM: 0x8009E9D8 (144 bytes)
 */
#include "native/types.h"

void billboard_yaw_mtx(Mtx4F *m)
{
    f32 a = look_mtx.f[2];
    f32 b = look_mtx.f[10];
    f32 len = sqrtf(a * a + b * b);

    if (len < billboard_yaw_min_len) {
        a = 0.0f;
        b = 1.0f;
    } else {
        a = a / len;
        b = b / len;
    }
    m->f[0] = -b;
    m->f[4] = 0.0f;
    m->f[8] = -a;
    m->f[1] = 0.0f;
    m->f[9] = 0.0f;
    m->f[2] = a;
    m->f[6] = 0.0f;
    m->f[10] = -b;
    m->f[5] = 1.0f;
}

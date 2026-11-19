/*
 * billboard_yaw_mtx — builds a rotation about y that faces the camera.
 *
 * Takes elements 2 and 10 of the view matrix at 0x801613F0, normalises them
 * (using (0, 1) when their length is under the limit at 0x80123B00) and writes a
 * matrix whose rows are (-b, 0, a), (0, 1, 0) and (-a, 0, -b) into the output.
 *
 * Native: the output is a Mtx4F (the caller passes billboard_mtx); elements 2 and 10 of the view matrix are the model's
 * unk_801613F8 and unk_80161418 (the only two words of it any port reads here), the length limit is unk_80123B00.
 *
 * ROM: 0x8009E9D8 (144 bytes)
 */
#include <math.h>
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"

void billboard_yaw_mtx(Mtx4F *m);

/* billboard_yaw_mtx @ 0x8009E9D8 */
void billboard_yaw_mtx(Mtx4F *m)
{
    f32 a = unk_801613F8;
    f32 b = unk_80161418;
    f32 len = sqrtf(a * a + b * b);

    if (len < unk_80123B00) {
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

PPRet pp_thunk_billboard_yaw_mtx(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    billboard_yaw_mtx((Mtx4F *)nat_map_host(a[0].v.i));
    return r;
}
const PPPortInfo pp_info_billboard_yaw_mtx = { "billboard_yaw_mtx", 0x8009E9D8u, "i", 'v', 32, pp_thunk_billboard_yaw_mtx, 'g' };

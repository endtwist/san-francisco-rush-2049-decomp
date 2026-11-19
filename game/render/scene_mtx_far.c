/*
 * scene_mtx_far — builds a fixed-point Mtx for a far backdrop object, pulled in to a fixed distance.
 *
 * Arguments: view index, the object record (3x3 rotation at +0, position at
 * +36), the output Mtx, a scale and an "absolute" flag. The position is taken
 * relative to the view's camera position unless absolute is set. A
 * position farther than 1600 units from the camera is scaled back to exactly
 * 1600 along the same direction, and the rotation is shrunk by the same
 * factor so the object keeps its apparent size. Writes the rotation (scaled
 * by 65536), the position (scaled by 2^20) and the given scale (by 65536)
 * as an N64 Mtx. No return value.
 *
 * ROM: 0x8009D708 (660 bytes)
 */
#include <math.h>
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "scene_native.h"
#include "thunk_words.h"

void scene_mtx_far(s32 view, const f32 (*obj)[3], u32 *m, f32 scale, s32 absolute);

/* Builds the RDP fixed-point matrix (16 words: integer halves in m[0..7], fraction halves in m[8..15]) of a far object: the translation
 * is taken relative to the view's position unless `absolute`, and a vector longer than 1600 is brought back to 1600 (the rotation
 * rows are scaled down by the same factor). obj is a 4x3 f32 record: three rotation rows, then the translation. */
void scene_mtx_far(s32 view, const f32 (*obj)[3], u32 *m, f32 scale, s32 absolute)
{
    const f32 *pos = obj[3];
    f32 x, y, z, s;
    s32 xi, yi, zi, wi;
    s32 row;

    if (absolute) {
        x = pos[0];
        y = pos[1];
        z = pos[2];
    } else {
        const View *v = &NAT_AT(views, view);

        x = pos[0] - v->pos_24[0];
        y = pos[1] - v->pos_24[1];
        z = pos[2] - v->pos_24[2];
    }
    s = sqrtf((x * x + y * y) + z * z);
    if (s > 1.6e3f) {
        s = 1.6e3f / s;
        x = x * s;
        y = y * s;
        z = z * s;
    } else {
        s = 1.0f;
    }
    xi = pp_f2i_s32(x * 1048576.0f);
    yi = pp_f2i_s32(y * 1048576.0f);
    zi = pp_f2i_s32(z * 1048576.0f);
    wi = pp_f2i_s32(scale * 65536.0f);
    m[6] = ((u32)xi & 0xFFFF0000u) | ((u32)yi >> 16);
    m[14] = ((u32)xi << 16) | ((u32)yi & 0xFFFFu);
    m[7] = ((u32)zi & 0xFFFF0000u) | ((u32)wi >> 16);
    m[15] = ((u32)zi << 16) | ((u32)wi & 0xFFFFu);
    s = s * (f32)65536;
    for (row = 0; row < 3; row++) {
        s32 a = pp_f2i_s32(obj[row][0] * s);
        s32 b = pp_f2i_s32(obj[row][1] * s);
        s32 c = pp_f2i_s32(obj[row][2] * s);

        m[2 * row] = ((u32)a & 0xFFFF0000u) | ((u32)b >> 16);
        m[2 * row + 8] = ((u32)a << 16) | ((u32)b & 0xFFFFu);
        m[2 * row + 1] = (u32)c & 0xFFFF0000u;
        m[2 * row + 9] = (u32)c << 16;
    }
}

PPRet pp_thunk_scene_mtx_far(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    ThunkWords obj, m;

    scene_mtx_far((s32)a[0].v.i, (const f32 (*)[3])thunk_words_load(&obj, a[1].v.i, 12), (u32 *)thunk_words_load(&m, a[2].v.i, 16),
                  a[3].v.f, (s32)a[4].v.i);
    thunk_words_store(&m);
    return r;
}
const PPPortInfo pp_info_scene_mtx_far = { "scene_mtx_far", 0x8009D708u, "iiifi", 'v', 32, pp_thunk_scene_mtx_far, 'g' };

/*
 * scene_mtx_axes — builds a fixed-point N64 Mtx from a float basis matrix and a position.
 *
 * Arguments: view index, a 4x4 float matrix whose first three columns give
 * the axes, a position (vec3), the output Mtx, a w value and an "absolute"
 * flag. The position is taken relative to the view's camera position
 * (0x80150B70 + 152*view + 36) unless absolute is set. Returns 0 without
 * writing when any component of the position is outside +-2048. Otherwise it
 * writes the 3x3 axes scaled by 65536, the position scaled by 2^20 and w
 * scaled by 65536 into the Mtx (integer halves in words 0-7, fraction halves
 * in words 8-15) and returns 1.
 *
 * ROM: 0x8009D99C (692 bytes)
 */
#include "native/types.h"
#include "scene_native.h"
#include "thunk_words.h"

s32 scene_mtx_axes(s32 view, const f32 (*axes)[4], const f32 *pos, u32 *out, f32 w, s32 absolute);

/* Builds the RDP fixed-point matrix (integer halves in out[0..7], fraction halves in out[8..15]) of an object with the given axes (the
 * upper 3x3 of a 4x4 f32 matrix) at `pos`, relative to the view unless `absolute`. 0 (nothing written) when the position is not
 * inside (-2048, 2048) on every axis, else 1. */
s32 scene_mtx_axes(s32 view, const f32 (*axes)[4], const f32 *pos, u32 *out, f32 w, s32 absolute)
{
    f32 x, y, z;
    s32 a, b, c, d;
    s32 col;

    if (absolute != 0) {
        x = pos[0];
        y = pos[1];
        z = pos[2];
    } else {
        const View *v = &NAT_AT(views, view);

        x = pos[0] - v->eye[0];
        y = pos[1] - v->eye[1];
        z = pos[2] - v->eye[2];
    }
    if (x <= -2048.0f || x >= 2048.0f)
        return 0;
    if (y <= -2048.0f || y >= 2048.0f)
        return 0;
    if (z <= -2048.0f || z >= 2048.0f)
        return 0;
    a = pp_f2i_s32(x * 1048576.0f);
    b = pp_f2i_s32(y * 1048576.0f);
    c = pp_f2i_s32(z * 1048576.0f);
    d = pp_f2i_s32(w * 65536.0f);
    out[6] = ((u32)a & 0xFFFF0000u) | ((u32)b >> 16);
    out[14] = ((u32)a << 16) | ((u32)b & 0xFFFFu);
    out[7] = ((u32)c & 0xFFFF0000u) | ((u32)d >> 16);
    out[15] = ((u32)c << 16) | ((u32)d & 0xFFFFu);
    for (col = 0; col < 3; col++) {
        a = pp_f2i_s32(axes[0][col] * 65536.0f);
        b = pp_f2i_s32(axes[1][col] * 65536.0f);
        c = pp_f2i_s32(axes[2][col] * 65536.0f);
        out[2 * col] = ((u32)a & 0xFFFF0000u) | ((u32)b >> 16);
        out[2 * col + 8] = ((u32)a << 16) | ((u32)b & 0xFFFFu);
        out[2 * col + 1] = (u32)c & 0xFFFF0000u;
        out[2 * col + 9] = (u32)c << 16;
    }
    return 1;
}

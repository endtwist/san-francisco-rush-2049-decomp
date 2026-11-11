/* Rush2049-Win/src/vmath.h — tiny float vector / matrix helpers (host code,
 * the Swift app's simd usage). Matrices are column-major float[16] (GL). */
#ifndef RUSH_VMATH_H
#define RUSH_VMATH_H
#include <math.h>

typedef struct { float x, y, z; } V3;

static inline V3 v3(float x, float y, float z) { V3 r = { x, y, z }; return r; }
static inline V3 v3add(V3 a, V3 b) { return v3(a.x + b.x, a.y + b.y, a.z + b.z); }
static inline V3 v3sub(V3 a, V3 b) { return v3(a.x - b.x, a.y - b.y, a.z - b.z); }
static inline V3 v3mul(V3 a, float s) { return v3(a.x * s, a.y * s, a.z * s); }
static inline float v3dot(V3 a, V3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static inline V3 v3cross(V3 a, V3 b) { return v3(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x); }
static inline float v3len(V3 a) { return sqrtf(v3dot(a, a)); }
static inline V3 v3norm(V3 a) { float l = v3len(a); return l > 0 ? v3mul(a, 1.0f / l) : a; }
static inline int v3eq(V3 a, V3 b) { return a.x == b.x && a.y == b.y && a.z == b.z; }

typedef struct { float x, y, z, w; } Quat;

/* rotation matrix (columns c0 c1 c2, orthonormal, right-handed) -> quaternion */
static inline Quat quat_from_cols(V3 c0, V3 c1, V3 c2)
{
    float m00 = c0.x, m11 = c1.y, m22 = c2.z, tr = m00 + m11 + m22;
    Quat q;
    if (tr > 0) {
        float s = sqrtf(tr + 1.0f) * 2;
        q.w = 0.25f * s; q.x = (c1.z - c2.y) / s; q.y = (c2.x - c0.z) / s; q.z = (c0.y - c1.x) / s;
    } else if (m00 > m11 && m00 > m22) {
        float s = sqrtf(1.0f + m00 - m11 - m22) * 2;
        q.w = (c1.z - c2.y) / s; q.x = 0.25f * s; q.y = (c1.x + c0.y) / s; q.z = (c2.x + c0.z) / s;
    } else if (m11 > m22) {
        float s = sqrtf(1.0f + m11 - m00 - m22) * 2;
        q.w = (c2.x - c0.z) / s; q.x = (c1.x + c0.y) / s; q.y = 0.25f * s; q.z = (c2.y + c1.z) / s;
    } else {
        float s = sqrtf(1.0f + m22 - m00 - m11) * 2;
        q.w = (c0.y - c1.x) / s; q.x = (c2.x + c0.z) / s; q.y = (c2.y + c1.z) / s; q.z = 0.25f * s;
    }
    return q;
}

static inline Quat quat_slerp(Quat a, Quat b, float t)
{
    float d = a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w;
    if (d < 0) { b.x = -b.x; b.y = -b.y; b.z = -b.z; b.w = -b.w; d = -d; }
    float wa, wb;
    if (d > 0.9995f) { wa = 1 - t; wb = t; }
    else { float th = acosf(d), s = sinf(th); wa = sinf((1 - t) * th) / s; wb = sinf(t * th) / s; }
    Quat r = { a.x * wa + b.x * wb, a.y * wa + b.y * wb, a.z * wa + b.z * wb, a.w * wa + b.w * wb };
    float l = sqrtf(r.x * r.x + r.y * r.y + r.z * r.z + r.w * r.w);
    if (l > 0) { r.x /= l; r.y /= l; r.z /= l; r.w /= l; }
    return r;
}

static inline void quat_cols(Quat q, V3 *c0, V3 *c1, V3 *c2)
{
    float x = q.x, y = q.y, z = q.z, w = q.w;
    *c0 = v3(1 - 2 * (y * y + z * z), 2 * (x * y + z * w), 2 * (x * z - y * w));
    *c1 = v3(2 * (x * y - z * w), 1 - 2 * (x * x + z * z), 2 * (y * z + x * w));
    *c2 = v3(2 * (x * z + y * w), 2 * (y * z - x * w), 1 - 2 * (x * x + y * y));
}

static inline void m4_mul(float *o, const float *a, const float *b)   /* o = a * b */
{
    float r[16];
    for (int c = 0; c < 4; c++)
        for (int rr = 0; rr < 4; rr++)
            r[c * 4 + rr] = a[0 * 4 + rr] * b[c * 4 + 0] + a[1 * 4 + rr] * b[c * 4 + 1] + a[2 * 4 + rr] * b[c * 4 + 2] + a[3 * 4 + rr] * b[c * 4 + 3];
    for (int i = 0; i < 16; i++) o[i] = r[i];
}

/* right-handed look-at (same as the Swift GameCamera.viewMatrix) */
static inline void m4_lookat(float *m, V3 eye, V3 target, V3 up)
{
    V3 f = v3norm(v3sub(target, eye)), r = v3norm(v3cross(f, up)), u = v3cross(r, f);
    float t[16] = { r.x, u.x, -f.x, 0, r.y, u.y, -f.y, 0, r.z, u.z, -f.z, 0,
                    -v3dot(r, eye), -v3dot(u, eye), v3dot(f, eye), 1 };
    for (int i = 0; i < 16; i++) m[i] = t[i];
}

/* GL perspective (clip z -1..1); fovy degrees */
static inline void m4_persp(float *m, float fovy, float aspect, float n, float f)
{
    float ys = 1.0f / tanf(fovy * 3.14159265f / 360.0f), xs = ys / aspect;
    float t[16] = { xs, 0, 0, 0, 0, ys, 0, 0, 0, 0, (f + n) / (n - f), -1, 0, 0, 2 * f * n / (n - f), 0 };
    for (int i = 0; i < 16; i++) m[i] = t[i];
}

#endif

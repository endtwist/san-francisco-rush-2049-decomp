/* camera_follow_path @ 0x800C46D0 (1484 B) — hand decompilation from the ROM
 * disassembly. Builds a camera/heading matrix at a path point: position p from
 * one of three s16 point tables (path < 0: the main track points D_801407F4;
 * mode == 0: per-path tables D_8012E5E8; else the branch tables D_801407FC),
 * direction d to the next point (wrapping via D_80151CE8 section data),
 * normalised; then either the trigger-zone orientation (camera_trigger_check)
 * or a plain yaw/pitch matrix. -O3 IPA: the out matrix arrives in $s0
 * (argmap a0,a1,a2,s0); func_8009C3F8 takes (f16, a0). */
#include "types.h"

extern void func_80098A54(f32 *v);
extern s32 camera_trigger_check(f32 *p, f32 *q, f32 *m);
extern f32 func_8009C3F8(f32 x, s32 flag);          /* IPA f16, a0 */
extern void func_800C4180(f32 *m, f32 *out);
extern f32 sinf(f32 x);
extern f32 cosf(f32 x);
extern f32 sqrtf(f32 x);
extern void func_800C40E8(f32 a, f32 b, f32 *m);

extern u16 D_801407F0;          /* main point count */
extern s16 *D_801407F4;         /* main points, 3 x s16 */
extern u8 *D_801407FC;          /* branch records, 0x10 stride */
extern u8 D_8012E5E8[];         /* per-path {u16 n; s16 *pts (4 x s16)} */
extern u8 D_80151CE8[];         /* sections, 0x50 stride */
extern s16 D_80151CEA;
extern f32 D_80123F84;

void camera_follow_path(s32 mode, s32 idx, s32 path, f32 *m)
{
    f32 p[3];
    f32 d[3];
    f32 q[4];
    f32 r;
    s16 *v0;
    s16 *v1;
    u8 *br;
    u8 *rec;
    s16 *pts;
    s32 t;
    s32 a1;
    f32 ang;
    f32 s;
    f32 c;
    f32 len;

    if (path < 0) {
        v0 = (s16 *)((u8 *)D_801407F4 + idx * 6);
        p[0] = v0[0];
        p[1] = v0[1];
        p[2] = v0[2];
        if (idx + 1 == D_801407F0) {
            t = *(s16 *)(D_80151CE8 + D_80151CEA * 0x50 + 0x2E);
            v1 = (s16 *)((u8 *)D_801407F4 + t * 6);
            d[0] = v1[0] - v0[0];
            d[1] = v1[1] - v0[1];
            d[2] = v1[2] - v0[2];
        } else {
            d[0] = v0[3] - v0[0];
            d[1] = v0[4] - v0[1];
            d[2] = v0[5] - v0[2];
        }
    } else if (mode == 0) {
        pts = *(s16 **)(D_8012E5E8 + path * 8 + 4);
        v0 = pts + idx * 4;
        p[0] = v0[0];
        p[1] = v0[1];
        p[2] = v0[2];
        if (idx + 1 == *(u16 *)(D_8012E5E8 + path * 8)) {
            t = *(s16 *)(D_80151CE8 + D_80151CEA * 0x50 + 0x30 + path * 2);
            v1 = pts + t * 4;
            d[0] = v1[0] - v0[0];
            d[1] = v1[1] - v0[1];
            d[2] = v1[2] - v0[2];
        } else {
            d[0] = v0[4] - v0[0];
            d[1] = v0[5] - v0[1];
            d[2] = v0[6] - v0[2];
        }
    } else {
        br = D_801407FC + path * 16;
        v0 = (s16 *)(*(u8 **)(br + 0xC) + idx * 6);
        p[0] = v0[0];
        p[1] = v0[1];
        p[2] = v0[2];
        if (idx + 1 == *(u16 *)(br + 0xA)) {
            a1 = *(s8 *)(br + 4);
            if (a1 >= 0) {
                rec = D_801407FC + a1 * 16;
                v1 = (s16 *)(*(u8 **)(rec + 0xC) + *(u16 *)(br + 6) * 6);
            } else {
                v1 = (s16 *)((u8 *)D_801407F4 + *(u16 *)(br + 6) * 6);
            }
            d[0] = (f32)v1[0] - p[0];
            d[1] = (f32)v1[1] - p[1];
            d[2] = (f32)v1[2] - p[2];
        } else {
            d[0] = (f32)v0[3] - p[0];
            d[1] = (f32)v0[4] - p[1];
            d[2] = (f32)v0[5] - p[2];
        }
    }
    func_80098A54(d);
    if (camera_trigger_check(p, q, m) != 0) {
        ang = func_8009C3F8(d[0], 0);
        if (d[2] < 0.0f) {
            ang = D_80123F84 - ang;
        }
        func_800C4180(m, &r);
        s = sinf(ang + r);
        c = cosf(ang + r);
    } else {
        len = sqrtf(d[2] * d[2] + d[0] * d[0]);
        s = d[1];
        if (d[2] < 0.0f) {
            s = -d[1];
        }
        m[0] = 1.0f;
        m[5] = -s;
        m[1] = 0.0f;
        m[2] = 0.0f;
        m[3] = 0.0f;
        m[4] = len;
        m[6] = 0.0f;
        m[7] = s;
        m[8] = len;
        s = d[0];
        c = d[2];
    }
    func_800C40E8(-s, c, m);
}

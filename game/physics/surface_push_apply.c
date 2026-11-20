/*
 * surface_push_apply — applies a push from the surface under a car (boost or wind strip).
 *
 * m is the car body; its push record (car+0x648) gives a magnitude (flags bits
 * 11-15) and a direction (three s16 scaled by 1/16384, or a scene direction
 * when flag 0x20 is set). When flag 0x10 is set and the magnitude (x8) exceeds
 * 50 it adds a force that drives the car's speed along the direction towards
 * magnitude * 1.4667 (mass-scaled) and returns. Otherwise it counts the wheels
 * that carry no load and sit on a surface with flag 0x30: three or more of
 * them add x and z torque from the push, and fewer add a 30 * mass force to
 * each such wheel.
 *
 * ROM: 0x800E1F80 (1060 bytes)
 *
 * Native: m is the Car (the mass the code scales by is the word at +0x5C0, Car.mass_scale: the old name `Car_x.mass`), its push record the CollPoly it stands on (the address word Car.unk_648, made with nat_obj_at: flags +2, direction = the first three body words), the
 * wheel loads Car.wheel_gap[], the wheel surfaces the polygon numbers wheelPoly_5A0[] (CollPoly records of the road table). The vectors
 * the original keeps in its frame are locals; the three vector callees are called directly.
 *
 * dc-direct: 0x800A61B0=math/mat3_mul_vec3.c, 0x8008E0B8=math/vec3_normalize.c, 0x800C1A00=camera/camera_scene_dir_get.c
 */
#include <stddef.h>
#include "pp_rt.h"
#include "native/nat_idx.h"
#include "native/types.h"
#include "native/nat_thunk.h"
#include "camera/camera_native.h"

/* the twelve force words at +100 are four wheel vectors, the nine words at +748 a 3x3 matrix: contiguous members */
_Static_assert(offsetof(Car, TIREFORCE_3_z_90) == offsetof(Car, TIREFORCE_0_x) + 11 * sizeof(f32), "Car wheel force words are not contiguous");
_Static_assert(offsetof(Car, UV_22_30C) == offsetof(Car, UV_00_2EC) + 8 * sizeof(f32), "Car body matrix words are not contiguous");
_Static_assert(offsetof(Car, RWV_z_228) == offsetof(Car, RWV_x_220) + 2 * sizeof(f32), "Car RWV words are not contiguous");
_Static_assert(offsetof(Car, CENTERFORCE_z) == offsetof(Car, CENTERFORCE_x) + 2 * sizeof(f32), "Car CENTERFORCE words are not contiguous");

void mat3_mul_vec3(const f32 *vec, f32 *out, const f32 *mat);
f32 pp_vec3_normalize(f32 *v);
void camera_scene_dir_get(s32 id, f32 *out);
void surface_push_apply(Car *m);

/* surface_push_apply @ 0x800E1F80 */
void surface_push_apply(Car *m)
{
    f32 a[3];      /* the frame's +0 vector */
    f32 b[3];      /* +12 */
    const CollPoly *p = (const CollPoly *)nat_obj_at(NAT_SID_CollPoly, m->unk_648);
    s32 i;
    s32 count = 0;
    s32 mag;
    u32 mask = 0;
    f32 d;
    const f32 *uv = &m->RWV_x_220;
    f32 *force = &m->CENTERFORCE_x;
    const f32 *body_uv = &m->UV_00_2EC;
    f32 *wheel_force = &m->TIREFORCE_0_x;

    mag = (p->cnt & 63488) >> 11;
    if (p->cnt & 16) {
        mag = mag * 8;
        if (mag > 50) {
            a[0] = (f32)(s32)p->body[0] * (1.0f / 16384.0f);
            a[1] = (f32)(s32)p->body[1] * (1.0f / 16384.0f);
            a[2] = (f32)(s32)p->body[2] * (1.0f / 16384.0f);
            d = (a[0] * uv[0] + a[1] * uv[1]) + a[2] * uv[2];
            d = (f32)mag * 1.4666667f - d;
            d = d * m->mass_scale;
            b[0] = a[0] * d;
            b[1] = a[1] * d;
            b[2] = a[2] * d;
            mat3_mul_vec3(b, a, body_uv);
            force[0] = force[0] + a[0];
            force[1] = force[1] + a[1];
            force[2] = force[2] + a[2];
            return;
        }
    }
    for (i = 0; i < 4; i++) {
        if (m->wheel_gap[i] <= 0.0f) {
            if (coll_poly_at(m->wheelPoly_5A0[i])->cnt & 48) {
                count++;
                mask = mask | (u32)(1 << (i & 31));
            }
        }
    }
    if (count >= 3) {
        if (p->cnt & 32) {
            camera_scene_dir_get(mag, a);
            m->RWR[0] = m->RWR[0] + a[0] * m->dt_634_;
            m->RWR[2] = m->RWR[2] + a[2] * m->dt_634_;
        } else {
            d = ((f32)mag * 1.4666667f) * m->dt_634_;
            m->RWR[0] = m->RWR[0] + (d * (f32)(s32)p->body[0]) * (1.0f / 16384.0f);
            m->RWR[2] = m->RWR[2] + (d * (f32)(s32)p->body[2]) * (1.0f / 16384.0f);
        }
        return;
    }
    for (i = 0; i < 4; i++) {
        if ((u32)(1 << (i & 31)) & mask) {
            f32 *w = wheel_force + 3 * i;

            if (p->cnt & 32) {
                camera_scene_dir_get(mag, a);
                pp_vec3_normalize(a);
            } else {
                a[0] = (f32)(s32)p->body[0] * (1.0f / 16384.0f);
                a[1] = (f32)(s32)p->body[1] * (1.0f / 16384.0f);
                a[2] = (f32)(s32)p->body[2] * (1.0f / 16384.0f);
            }
            a[0] = a[0] * (3.0e1f * m->mass_scale);
            a[1] = a[1] * (3.0e1f * m->mass_scale);
            a[2] = a[2] * (3.0e1f * m->mass_scale);
            mat3_mul_vec3(a, b, body_uv);
            w[0] = w[0] + b[0];
            w[1] = w[1] + b[1];
            w[2] = w[2] + b[2];
        }
    }
}

PPRet pp_thunk_surface_push_apply(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    surface_push_apply((Car *)nat_ptr(a[0].v.i));
    return r;
}
const PPPortInfo pp_info_surface_push_apply = { "surface_push_apply", 0x800E1F80u, "i", 'v', 32, pp_thunk_surface_push_apply, 'g' };

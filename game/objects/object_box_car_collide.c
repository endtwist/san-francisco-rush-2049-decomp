/*
 * object_box_car_collide — tests a car against a box-shaped object and reports a hit.
 *
 * Takes the object, a pointer to the car slot, and two unused arguments. The
 * box record is entry (object +101) of the 64-byte table at *0x80150F38. It
 * returns 0 immediately for a non-collidable car or when the squared centre
 * distance exceeds the squared sum of the box radius and the car radius. Then
 * each of the car's four corner points is carried into the box's local frame
 * and compared with the box's min and max extents; for the first corner inside
 * it calls car_object_collide with the car, the box, the centre offset and the
 * local point. The function always returns 0.
 *
 * Native: the object is a Target (index: the slot of its body), the car a Car, the box a MovcollBody with its MovcollRec (box limits, y limits,
 * radius), the car slot a pointer to an s16 (the thunk reads it). A car slot outside 0..5 and a body index below 0 are faults. The three vectors
 * (the centre offset, the corner in the car frame and in the box frame) are locals. The callees vec3_mul_mat3, mat3_mul_vec3 and car_object_collide
 * are the native functions, called directly in the end state; under the harness their registry calls are replayed and the results are the
 * recorded ones (nat_stage.h; the original's frame is 40 bytes: the offset at +0, the corner at +12, the box-frame point at +24).
 *
 * ROM: 0x8010C02C (696 bytes)
 * dc-direct: 0x800FD9F8=physics/car_object_collide.c, 0x8009E820=math/vec3_mul_mat3.c, 0x800A61B0=math/mat3_mul_vec3.c
 */
#include <stddef.h>
#include "pp_rt.h"
#include "rom_calls.h"
#undef object_box_car_collide   /* rom_calls.h names the callers' macro; this file defines the function */
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "native/nat_stage.h"
#include "native/nat_thunk.h"
#include "physics/movcoll_native.h"

/* the four corner points of a car are twelve consecutive floats (Car.BODYR_0_x .. BODYR_3_z_120), the orientation nine (reckon_UV_00 .. _22) */
_Static_assert(offsetof(Car, BODYR_3_z_120) - offsetof(Car, BODYR_0_x) == 11 * sizeof(f32), "Car.BODYR is one block of 4 x 3 floats");
_Static_assert(offsetof(Car, reckon_UV_22) - offsetof(Car, reckon_UV_00) == 8 * sizeof(f32), "Car.reckon_UV is one 3x3 matrix");

s32 pp_object_box_car_collide(const Target *object, const s16 *index, const void *arg2, const void *arg3);
void (vec3_mul_mat3)(const f32 *vec, f32 *out, const f32 *mat);
void (mat3_mul_vec3)(const f32 *vec, f32 *out, const f32 *mat);
void (car_object_collide)(s32 unused, Car *car, const MovcollBody *body, const f32 *dir, const f32 *pos);

/* object_box_car_collide @ 0x8010C02C */
s32 pp_object_box_car_collide(const Target *object, const s16 *index, const void *arg2, const void *arg3)
{
    Car *car;
    const MovcollBody *other;
    const MovcollRec *box;
    f32 dir[3];     /* the car's position relative to the body's */
    f32 corner[3];  /* a corner point of the car, in the car's frame, then in the world, then relative to the body */
    f32 local[3];   /* the corner in the body's frame */
    f32 radius;
    f32 radius_squared;
    f32 distance;
    s32 i;
    s32 hit;

    (void)arg2;
    (void)arg3;
    car = &NAT_AT(cars, *index);
    if (!car->done_a)
        return 0;
    other = movcoll_body(object->index);
    box = other->record;
    dir[0] = car->reckonRWR[0] - other->pos[0];
    dir[1] = car->reckonRWR[1] - other->pos[1];
    dir[2] = car->reckonRWR[2] - other->pos[2];
    for (i = 0, distance = (f32)0.0; i < 3; i++)
        distance = distance + dir[i] * dir[i];
    radius = box->radius + car->colrad;
    radius_squared = radius * radius;
    if (distance > radius_squared)
        return 0;
    for (i = 0; i < 4; i++) {
        const f32 *car_corner = &car->BODYR_0_x + i * 3;

        NAT_CALL(vec3_mul_mat3(nat_map_n64(car_corner), NAT_FRAME_ADDR(40, 12), nat_map_n64(&car->reckon_UV_00)),
                 (vec3_mul_mat3)(car_corner, corner, &car->reckon_UV_00),
                 nat_local_f32v(NAT_FRAME_ADDR(40, 12), corner, 3));
        corner[0] = car->reckonRWR[0] + corner[0];
        corner[1] = car->reckonRWR[1] + corner[1];
        corner[2] = car->reckonRWR[2] + corner[2];
        corner[0] = corner[0] - other->pos[0];
        corner[1] = corner[1] - other->pos[1];
        corner[2] = corner[2] - other->pos[2];
        NAT_STAGE_F32V(NAT_FRAME_ADDR(40, 12), corner, 3);
        NAT_CALL(mat3_mul_vec3(NAT_FRAME_ADDR(40, 12), NAT_FRAME_ADDR(40, 24), nat_map_n64(&other->m[0])),
                 (mat3_mul_vec3)(corner, local, other->m),
                 nat_local_f32v(NAT_FRAME_ADDR(40, 24), local, 3));
        if (local[0] > box->bodyr[1] || local[0] < box->bodyr[0])
            hit = 0;
        else if (local[1] > box->bodyy[0] || local[1] < box->bodyy[1])
            hit = 0;
        else if (local[2] > box->bodyr[2] || local[2] < box->bodyr[3])
            hit = 0;
        else
            hit = 1;
        if (hit) {
            NAT_STAGE_F32V(NAT_FRAME_ADDR(40, 0), dir, 3);
            NAT_CALL(car_object_collide((s32)nat_map_n64(car), nat_map_n64(car), nat_map_n64(other), NAT_FRAME_ADDR(40, 0), NAT_FRAME_ADDR(40, 24)),
                     (car_object_collide)(0, car, other, dir, local),
                     (void)0);
            return 0;
        }
    }
    return 0;
}

PPRet pp_thunk_object_box_car_collide(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    s16 slot = (s16)nt_rd16(a[1].v.i);
    r.i = (u32)pp_object_box_car_collide((const Target *)nat_obj_at(NAT_SID_Target, a[0].v.i), &slot, NULL, NULL);
    return r;
}
const PPPortInfo pp_info_object_box_car_collide = { "object_box_car_collide", 0x8010C02Cu, "iiii", 'i', 32, pp_thunk_object_box_car_collide, 'g' };

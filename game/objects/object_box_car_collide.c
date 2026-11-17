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
 * ROM: 0x8010C02C (696 bytes)
 */
#include "pp_rt.h"

s32 pp_object_box_car_collide(u32 object, u32 index, u32 arg2, s32 arg3);

/* object_box_car_collide @ 0x8010C02C */
s32 pp_object_box_car_collide(u32 object, u32 index, u32 arg2, s32 arg3)
{
    PP_FRAME(_fp, 40);
    {
        u32 car;
        u32 other;
        s32 mnum;
        f32 radius;
        f32 radius_squared;
        f32 distance;
        s32 i;
        s32 hit;
        mnum = pp_ld_s16(index);
        car = 0x8014A250u + (u32)mnum * 2056u;
        other = pp_ld_u32(0x80150F38u) + (u32)pp_ld_s8(object + 101 /*.index*/) * 64u;
        if (!pp_ld_s8(car + 2026 /*.collidable*/))
            {
                return 0;
            }
        pp_st_f32(_fp + 0 + 0 * 4u, pp_ld_f32(car + 1940 /*.position*/ + 0 * 4u) - pp_ld_f32(other + 40 /*.position*/ + 0 * 4u));
        pp_st_f32(_fp + 0 + 1 * 4u, pp_ld_f32(car + 1940 /*.position*/ + 1 * 4u) - pp_ld_f32(other + 40 /*.position*/ + 1 * 4u));
        pp_st_f32(_fp + 0 + 2 * 4u, pp_ld_f32(car + 1940 /*.position*/ + 2 * 4u) - pp_ld_f32(other + 40 /*.position*/ + 2 * 4u));
        for (i = 0, distance = (f32)0.0; i < 3; i++)
            {
                distance = distance + pp_ld_f32(_fp + 0 + (u32)i * 4u) * pp_ld_f32(_fp + 0 + (u32)i * 4u);
            }
        radius = pp_ld_f32(pp_ld_u32(other + 0 /*.body*/) + 24 /*.radius*/) + pp_ld_f32(car + 1620 /*.radius*/);
        radius_squared = radius * radius;
        if (distance > radius_squared)
            {
                return 0;
            }
        for (i = 0; i < 4; i++)
            {
                pp_call_v(0x8009E820u, "iii", "vec3_mul_mat3", 3, pp_ai(car + 244 /*.corners*/ + (u32)i * 12u), pp_ai(_fp + 12 + 0 /*.v*/), pp_ai(car + 1952 /*.basis*/ + 0 * 12u));
                pp_st_f32(_fp + 12 + 0 /*.c*/ + 0 /*.x*/, pp_ld_f32(car + 1940 /*.position*/ + 0 * 4u) + pp_ld_f32(_fp + 12 + 0 /*.c*/ + 0 /*.x*/));
                pp_st_f32(_fp + 12 + 0 /*.c*/ + 4 /*.y*/, pp_ld_f32(car + 1940 /*.position*/ + 1 * 4u) + pp_ld_f32(_fp + 12 + 0 /*.c*/ + 4 /*.y*/));
                pp_st_f32(_fp + 12 + 0 /*.c*/ + 8 /*.z*/, pp_ld_f32(car + 1940 /*.position*/ + 2 * 4u) + pp_ld_f32(_fp + 12 + 0 /*.c*/ + 8 /*.z*/));
                pp_st_f32(_fp + 12 + 0 /*.c*/ + 0 /*.x*/, pp_ld_f32(_fp + 12 + 0 /*.c*/ + 0 /*.x*/) - pp_ld_f32(other + 40 /*.position*/ + 0 * 4u));
                pp_st_f32(_fp + 12 + 0 /*.c*/ + 4 /*.y*/, pp_ld_f32(_fp + 12 + 0 /*.c*/ + 4 /*.y*/) - pp_ld_f32(other + 40 /*.position*/ + 1 * 4u));
                pp_st_f32(_fp + 12 + 0 /*.c*/ + 8 /*.z*/, pp_ld_f32(_fp + 12 + 0 /*.c*/ + 8 /*.z*/) - pp_ld_f32(other + 40 /*.position*/ + 2 * 4u));
                pp_call_v(0x800A61B0u, "iii", "mat3_mul_vec3", 3, pp_ai(_fp + 12 + 0 /*.v*/), pp_ai(_fp + 24), pp_ai(other + 4 /*.basis*/ + 0 * 12u));
                if (pp_ld_f32(_fp + 24 + 0 * 4u) > pp_ld_f32(pp_ld_u32(other + 0 /*.body*/) + 4 /*.xmax*/) || pp_ld_f32(_fp + 24 + 0 * 4u) < pp_ld_f32(pp_ld_u32(other + 0 /*.body*/) + 0 /*.xmin*/))
                    {
                        hit = 0;
                    }
                else
                    if (pp_ld_f32(_fp + 24 + 1 * 4u) > pp_ld_f32(pp_ld_u32(other + 0 /*.body*/) + 16 /*.ymax*/) || pp_ld_f32(_fp + 24 + 1 * 4u) < pp_ld_f32(pp_ld_u32(other + 0 /*.body*/) + 20 /*.ymin*/))
                        {
                            hit = 0;
                        }
                    else
                        if (pp_ld_f32(_fp + 24 + 2 * 4u) > pp_ld_f32(pp_ld_u32(other + 0 /*.body*/) + 8 /*.zmax*/) || pp_ld_f32(_fp + 24 + 2 * 4u) < pp_ld_f32(pp_ld_u32(other + 0 /*.body*/) + 12 /*.zmin*/))
                            {
                                hit = 0;
                            }
                        else
                            {
                                hit = 1;
                            }
                if (hit)
                    {
                        pp_call_v(0x800FD9F8u, "iiiii", "car_object_collide", 5, pp_ai((u32)(s32)car), pp_ai(car), pp_ai(other), pp_ai(_fp + 0), pp_ai(_fp + 24));
                        return 0;
                    }
            }
        return 0;
    }
}

PPRet pp_thunk_object_box_car_collide(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_object_box_car_collide(a[0].v.i, a[1].v.i, a[2].v.i, (s32)a[3].v.i);
    return r;
}
const PPPortInfo pp_info_object_box_car_collide = { "object_box_car_collide", 0x8010C02Cu, "iiii", 'i', 32, pp_thunk_object_box_car_collide, 'g' };

/*
 * skid_quad_init — starts the quad of a skid mark under one wheel.
 *
 * slot is the skid slot, player the car index, wheel the tire index and color
 * the RGB of the mark. It takes the slot position from the wheel position,
 * puts the left and right edge points 0.75 of the axle vector either side of
 * it (the axle runs from wheel|1 to wheel&2, corrected for wheel height) and
 * lifts both by a small constant (0x80123C08) to keep them off the road. The
 * effect object gets the current timer_sec, the colour with alpha 192, and its
 * display-list record is set from the quad.
 *
 * Native: the slot is a SkidMark and its effect object an EffectObj (spec structs); the car is cars[player] (wheel heights
 * wheelHeight_vj_wheelHeight, unk_760, unk_764, unk_768) and game_car[player] (the twelve wheel-position floats); the colour is the
 * three RGB bytes of the table the caller picks. The unit-vector helper (math/vector_copy_scale.c, converted with pointer arguments) is
 * called directly; the poly record routine is a port reached by address (pp_call). No session draws a skid mark: never called.
 *
 * ROM: 0x800AF8C0 (452 bytes)
 */
#include <stddef.h>
#include "pp_rt.h"
#include "rom_calls.h"
#include "native/nat_idx.h"
#include "native/types.h"
#include "native/nat.h"

/* the twelve wheel-position floats of a car (CarData.wheelPos, N64 +0x74) are consecutive members */
#define WHEELPOS_AT(k, m) (offsetof(CarData, m) == offsetof(CarData, dr_tirepos_0_dr_tirepos) + 4 * (k))
_Static_assert(WHEELPOS_AT(3, dr_tirepos_1_x) && WHEELPOS_AT(4, dr_tirepos_1_y) && WHEELPOS_AT(5, dr_tirepos_1_z) &&
               WHEELPOS_AT(6, dr_tirepos_2_x_8C) && WHEELPOS_AT(7, dr_tirepos_2_y_90) && WHEELPOS_AT(8, dr_tirepos_2_z_94) &&
               WHEELPOS_AT(9, dr_tirepos_3_x) && WHEELPOS_AT(10, dr_tirepos_3_y) && WHEELPOS_AT(11, dr_tirepos_3_z),
               "CarData wheel positions are not twelve consecutive floats");

#undef vector_copy_scale   /* the callee converts with pointer arguments (math/vector_copy_scale.c); rom_calls.h names the address form */
void vector_copy_scale(const f32 *src, f32 *dst);
void skid_quad_init(SkidMark *slot, s16 player, u32 wheel, const u8 *color);

/* skid_quad_init @ 0x800AF8C0 */
void skid_quad_init(SkidMark *slot, s16 player, u32 wheel, const u8 *color)
{
    const Car *m = &cars[NAT_IDX(player, 6)];
    const f32 *wheel_pos = game_car[NAT_IDX(player, 6)].dr_tirepos_0_dr_tirepos;
    const f32 wheel_height[4] = { m->wheelHeight_vj_wheelHeight, m->unk_760, m->unk_764, m->unk_768 };
    EffectObj *obj = slot->obj;
    f32 axle[3];
    f32 unit[3];
    s16 i;
    f32 up;
    f32 wid;

    for (i = 0; i < 3; i++)
        axle[i] = wheel_pos[NAT_IDX((wheel | 1) * 3 + i, 12)] - wheel_pos[NAT_IDX((wheel & 2) * 3 + i, 12)];
    axle[1] = axle[1] + (wheel_height[NAT_IDX(wheel | 1, 4)] - wheel_height[NAT_IDX(wheel & 2, 4)]);
    vector_copy_scale(axle, unit);
    for (i = 0; i < 3; i++) {
        wid = unit[i] * 0.75f;
        slot->pos[i] = wheel_pos[NAT_IDX(wheel * 3 + i, 12)];
        slot->left[i] = slot->pos[i] - wid;
        slot->right[i] = slot->pos[i] + wid;
    }
    up = k_skid.road_lift;
    slot->left[1] = slot->left[1] + up;
    slot->right[1] = slot->right[1] + up;
    obj->f8 = timer_sec;
    obj->color[0] = color[0];
    obj->color[1] = color[1];
    obj->color[2] = color[2];
    obj->color[3] = 192;
    /* the poly record routine is still a port reached by address */
    poly_record_set(nat_map_n64(obj->dl), 4, nat_map_n64(slot->quad), 0, nat_map_n64(obj->color), 0, 0);
}

PPRet pp_thunk_skid_quad_init(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    skid_quad_init((SkidMark *)nat_map_host(a[0].v.i), (s16)a[1].v.i, a[2].v.i, (const u8 *)nat_map_host(a[3].v.i));
    return r;
}
const PPPortInfo pp_info_skid_quad_init = { "skid_quad_init", 0x800AF8C0u, "iiii", 'v', 32, pp_thunk_skid_quad_init, 'g' };

/*
 * car_skids_update — grows or ends the skid marks of one car's four tyres.
 *
 * Does nothing with three or more human players. For each tyre, "on" means
 * the tyre's bit in the car's wheel flags (record +232), car+1732 == -1,
 * a terrain value other than 8 and a surface whose flag bits 48 are clear.
 * Not marking yet and on: start a new mark (take a node from the skid
 * pool 0x80155220, evicting the one farthest from the camera when it is
 * full, and initialise its quad at the wheel: edges 0.75 of the axle
 * width, lifted by a constant, alpha 192). Marking and on: extend it,
 * starting a new segment once the tyre has moved a unit past the last
 * one. Marking and off: close it with the midpoint. The mark colour comes
 * from 0x8011AD8C for terrain 0 and 0x80117438 otherwise.
 *
 * ROM: 0x800AFD5C (1060 bytes)
 *
 * Native: the car is cars[slot] (terrain halfwords sviscode[] / sviscode_3, wheel surfaces wheelPoly_5A0[], the airborne halfword respawn)
 * and game_car[slot] (wheel flags flags_E8, the twelve wheel-position floats); the four marks are skid_marks[4 * slot + i]. The original's
 * private copies of skid_quad_init, skid_mark_alloc and skid_segment_update are the converted functions (physics/skid_quad_init.c,
 * skid_segment_update.c), and segment_midpoint_store too, all called directly; only skid_tire_update, which the original keeps in
 * this file, is here. The mark colour is a local rgba array: the bytes of the shadow colour word at 0x8011AD8C (shadow_color_and_boxes.shadow_color_r / unk_2D / unk_2E_ and
 * car_shadow_alpha) for terrain 0, the four bytes of the table at 0x80117438 (skid_mark_rgba) otherwise.
 *
 * dc-direct: 0x800AFB38=physics/skid_segment_update.c, 0x800AF8C0=physics/skid_quad_init.c, 0x800AF844=physics/segment_midpoint_store.c, 0x8008B474=math/vector_copy_scale.c
 */
#include <stddef.h>
#include "pp_rt.h"
#include "native/nat_idx.h"
#include "native/types.h"
#include "native/nat.h"
#include "camera/camera_native.h"

/* the four terrain halfwords are sviscode[0..2] and sviscode_3 */
_Static_assert(offsetof(Car, sviscode_3) == offsetof(Car, sviscode) + 3 * sizeof(u16), "Car terrain halfwords are not contiguous");
/* the twelve wheel-position floats of a car (CarData, N64 +0x74) are consecutive members */
#define WHEELPOS_AT(k, m) (offsetof(CarData, m) == offsetof(CarData, dr_tirepos_0_dr_tirepos) + 4 * (k))
_Static_assert(WHEELPOS_AT(3, dr_tirepos_1_x) && WHEELPOS_AT(4, dr_tirepos_1_y) && WHEELPOS_AT(5, dr_tirepos_1_z) &&
               WHEELPOS_AT(6, dr_tirepos_2_x) && WHEELPOS_AT(7, dr_tirepos_2_y) && WHEELPOS_AT(8, dr_tirepos_2_z) &&
               WHEELPOS_AT(9, dr_tirepos_3_x) && WHEELPOS_AT(10, dr_tirepos_3_y) && WHEELPOS_AT(11, dr_tirepos_3_z),
               "CarData wheel positions are not twelve consecutive floats");

void skid_quad_init(SkidMark *slot, s16 player, u32 wheel, const u8 *color);
void skid_segment_start(SkidMark *ns, s16 slot, u32 tire, const u8 rgba[4]);
void segment_midpoint_store(SkidMark *p);
void car_skids_update(s32 slot);

/* skid_tire_update: extends the mark of one tyre, starting a new segment once the tyre has moved a unit past the last one */
static void skid_tire_update(SkidMark *ns, s16 slot, u32 tire, const u8 rgba[4])
{
    const f32 *wheel_pos = game_car[NAT_IDX(slot, 6)].dr_tirepos_0_dr_tirepos;
    f32 a[3];       /* the frame's +0 vector */
    f32 b[3];       /* +12 */
    f32 lensq;
    f32 len;
    f32 ds;
    f32 invlen;
    s32 i;

    skid_quad_init(ns, slot, tire, rgba);
    for (i = 0; i < 3; i++)
        a[i] = wheel_pos[NAT_IDX(tire * 3 + i, 12)] - ns->start[i];
    lensq = (a[0] * a[0] + a[1] * a[1]) + a[2] * a[2];
    if (ns->len_sq > 0.0f) {
        len = sqrtf(lensq);
        for (i = 0; i < 3; i++)
            b[i] = ns->dir[i] * len;
        for (i = 0; i < 3; i++)
            a[i] = ns->pos[i] - b[i];
        ds = (a[0] * a[0] + a[1] * a[1]) + a[2] * a[2];
        if (ds > 1.0f || lensq < ns->len_sq) {
            segment_midpoint_store(ns);
            skid_segment_start(ns, slot, tire, rgba);
        }
    } else if (lensq > 0.1f) {
        invlen = 1.0f / sqrtf(lensq);
        for (i = 0; i < 3; i++)
            ns->dir[i] = a[i] * invlen;
        ns->len_sq = lensq;
    }
}

/* car_skids_update @ 0x800AFD5C */
void car_skids_update(s32 slot)
{
    const Car *m;
    const u16 *terrain;
    SkidMark *ns;
    s32 i;
    s32 on;
    s32 laston;
    u8 rgba[4];

    if (num_humans >= 3)
        return;
    m = &cars[NAT_IDX(slot, 6)];
    terrain = &m->sviscode[0];
    for (i = 0; i < 4; i++) {
        ns = &skid_marks[nat_idx(slot * 4 + i, 24)];
        on = (game_car[NAT_IDX(slot, 6)].flags & wheel_skid_flag[i]) != 0 && m->respawn == -1 && terrain[i] != 8 && (coll_poly_at(m->wheelPoly[i])->cnt & 48) == 0;
        laston = ns->obj != NULL;
        if (terrain[i] == 0) {
            rgba[0] = shadow_color_and_boxes.shadow_color_r;
            rgba[1] = shadow_color_and_boxes.shadow_color_g;
            rgba[2] = shadow_color_and_boxes.shadow_color_b;
            rgba[3] = car_shadow_alpha;
        } else {
            rgba[0] = (u8)skid_mark_rgba[0];
            rgba[1] = (u8)skid_mark_rgba[1];
            rgba[2] = (u8)skid_mark_rgba[2];
            rgba[3] = (u8)skid_mark_rgba[3];
        }
        if (!laston && on) {
            skid_segment_start(ns, (s16)slot, (u32)i, rgba);
        } else if (laston && on) {
            skid_tire_update(ns, (s16)slot, (u32)i, rgba);
        } else if (laston && !on) {
            segment_midpoint_store(ns);
        }
    }
}

PPRet pp_thunk_car_skids_update(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    car_skids_update((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_car_skids_update = { "car_skids_update", 0x800AFD5Cu, "i", 'v', 32, pp_thunk_car_skids_update, 'g' };

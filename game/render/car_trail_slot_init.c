/*
 * car_trail_slot_init — sets up one trail visual slot (index idx) of a car.
 *
 * The slot is slot 16 + idx of the car's scene-node slot table (car_native.h). In game modes 2 and 6, or when the car's s7CA word is nonzero, it
 * only clears the callback. Otherwise it sets the callback (0x800924F4: the slot callback, a code address), the car and the index, creates a
 * scene object with a texture id from the texframes table (base 224), poses it at a height read from the per-car-type table at 0x8011B4B8,
 * hides it and calls car_vis_flag_clear for the slot.
 *
 * ROM: 0x800B0A88 (448 bytes)
 * Native: the pose vector is a local passed to scene_node_pose_set. A slot above the
 * six cars, or a trail slot index past the 21 slots of the table, is a fault (the original wrote into whatever followed the table).
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "car_native.h"

s32 scene_node_create_owned(s32 id, s16 layer, s16 parent, s32 flags, s16 row, s16 col, s32 dynamic);
void scene_node_pose_set(s16 node, const f32 *pos, const f32 *mat);
void scene_node_hide(s32 node, s32 mode, u32 views);
void car_vis_flag_clear(s16 car, s16 which);

void pp_car_trail_slot_init(s16 slot, s16 idx);

#define TRAIL_FIRST 16   /* the trail slots follow the 16 slots before them in the table */
/* the texture ids of the trail objects are entries 224 + 4 * parameter + idx of the texframes table; the model holds that stretch of the table
 * (0x80142980 ...) as texframes[218 ...]; the first trail entry is 224 */
#define TRAIL_TEX_FIRST 6

/* car_trail_slot_init @ 0x800B0A88 */
void pp_car_trail_slot_init(s16 slot, s16 idx)
{
    CarSlot *entry = &car_slot_table(slot)[nat_index(TRAIL_FIRST + idx, CAR_SLOT_COUNT, __LINE__)];
    const Car *car = &NAT_AT(cars, slot);
    s32 type;
    s32 tex;
    f32 pos[3];

    if (game_mode == 2 || game_mode == 6 || car->s7CA != 0) {
        entry->cb = 0;
        return;
    }
    entry->cb = pp_car_visuals_update;
    entry->index = slot;
    entry->idx = idx;
    type = car->car_type;
    pos[0] = 0.0f;
    pos[2] = 0.0f;
    pos[1] = NAT_AT(car_trail_offset, type).offset_y;
    tex = NAT_AT(car_param_idx.v, 13 + slot * 13 + type) * 4 + idx;
    entry->handle = (s16)scene_node_create_owned((s32)NAT_AT(texframes, 218 + tex + TRAIL_TEX_FIRST).res_id, 15, NAT_AT(car_part_slots, slot).model_nodes[0], 0, (s32)slot, -1, 1);
    scene_node_pose_set(entry->handle, pos, NULL);
    scene_node_hide(entry->handle, 1, 15);
    car_vis_flag_clear(slot, idx);
}

PPRet pp_thunk_car_trail_slot_init(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_car_trail_slot_init((s16)a[0].v.i, (s16)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_car_trail_slot_init = { "car_trail_slot_init", 0x800B0A88u, "ii", 'v', 32, pp_thunk_car_trail_slot_init, 'g' };

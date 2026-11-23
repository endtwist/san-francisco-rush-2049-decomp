/*
 * car_anim_slot_init — sets up one extra visual slot (index idx) of a car.
 *
 * The slot lives in the car record at +704 + 24 * idx. In game modes 2 and 6,
 * or when the car's +0x7CA word is nonzero, it only clears the slot callback.
 * Otherwise it sets the callback (0x80091874), slot and index, creates a scene
 * object whose texture id comes from the table at 0x801427C0 (entry chosen
 * from the car type plus idx, base 226), moves the node by a constant
 * (0x80123C1C) and hides it.
 *
 * ROM: 0x800B08FC (396 bytes)  car_anim_slot_init
 * ROM: 0x8008B3A0 (40 bytes)  scene_node_matrix_get
 *
 * Native: the slot is slot 18 + idx of the car's scene-node slot table (car_native.h; the trail slot it follows, 16 + idx, gives the owner
 * handle of the new object), the car is cars[slot], the node's object handle (scene_node_matrix_get) is the address word of its transform:
 * the height is the f32 at +40 of that record, reached through the address map (scene_native.h). A slot above the six cars or a slot index
 * past the 21 slots is a fault (the original wrote into whatever followed the table).
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "car_native.h"
#include "scene_native.h"

s32 scene_node_create_owned(s32 id, s16 layer, s16 parent, s32 flags, s16 row, s16 col, s32 dynamic);
void scene_node_hide(s32 node, s32 mode, u32 views);

void pp_car_anim_slot_init(s16 slot, s16 idx);

#define ANIM_FIRST 18    /* the animation slots follow the two trail slots (16, 17) */
#define TRAIL_FIRST 16

/* car_anim_slot_init @ 0x800B08FC */
void pp_car_anim_slot_init(s16 slot, s16 idx)
{
    CarSlot *table = car_slot_table(slot);
    CarSlot *entry = &table[nat_index(ANIM_FIRST + idx, CAR_SLOT_COUNT, __LINE__)];
    const Car *car = &NAT_AT(cars, slot);
    s32 tex;
    s32 hd;

    if (game_mode == 2 || game_mode == 6 || car->s7CA != 0) {
        entry->cb = 0;
        return;
    }
    entry->cb = car_anim_slot_update;
    entry->index = slot;
    entry->idx = idx;
    tex = NAT_AT(car_param_idx.v, 13 + slot * 13 + car->car_type) * 4 + idx + 226;
    entry->handle = (s16)scene_node_create_owned((s32)NAT_AT(texframes, tex).res_id, 15, (s32)table[nat_index(TRAIL_FIRST + idx, CAR_SLOT_COUNT, __LINE__)].handle, 0, (s32)slot, -1, 1);
    hd = entry->handle;
    *scene_node_obj_f32(hd, 40) = car_anim_node_height;
    scene_node_hide(entry->handle, 1, 15);
}

PPRet pp_thunk_car_anim_slot_init(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_car_anim_slot_init((s16)a[0].v.i, (s16)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_car_anim_slot_init = { "car_anim_slot_init", 0x800B08FCu, "ii", 'v', 32, pp_thunk_car_anim_slot_init, 'g' };

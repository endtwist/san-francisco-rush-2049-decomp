/*
 * car_slot_nodes_init — sets up the scene nodes of one car slot.
 *
 * Takes a car slot index and works on the slot record at 0x80139320 + slot * 64
 * and the car record at 0x80152818 + slot * 952. It stores a callback address
 * (0x80093B20) at car +628, copies the slot's root node id to car +614 and the
 * slot index to car +616, and shows that node (scene_node_show). When the slot's
 * flag byte at 0x8014A258 + slot * 2056 is 2 it also creates three model nodes
 * with scene_node_create_owned from the ids at 0x8014296C, 0x8014296E and 0x8014296A,
 * keeps their handles in the slot record (+8, +12, +4) and sets the car's scale
 * values at +888, +892 and +884 to 0.25, 0.5 and 0.25. In game mode 4 or 6 with
 * the s16 at 0x8014A108 at 3 or more, the node in slot +20 is hidden.
 *
 * ROM: 0x800AF690 (436 bytes)
 * Native: the slot record is car_part_slots[slot] (CarPartSlot, the first six records) and the car game_car[slot]; the callback stored in the car is the ROM code address 0x80093B20 (a callback id until the callee is converted); a slot outside the six is a fault (NAT_AT).
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat_bounds.h"
#include "render/car_native.h"
#include "rom_calls.h"
#undef scene_node_show
void scene_node_show(s32 node, s32 mode, u32 views);
#undef scene_node_hide
void scene_node_hide(s32 node, s32 mode, u32 views);
s32 scene_node_create_owned(s32 id, s16 layer, s16 parent, s32 flags, s16 row, s16 col, s32 dynamic);

void pp_car_slot_nodes_init(s16 arg0);

/* The slot record is car_part_slots[slot] (root node id, three node handles, the hidden node) and the car is game_car[slot]. The callback stored
 * in the car is the ROM code address 0x80093B20 (a callback id until the callee is converted). A slot outside the six is a fault (NAT_AT). */
void pp_car_slot_nodes_init(s16 arg0)
{
    CarPartSlot *slot = &NAT_AT(car_part_slots, arg0);
    CarData *car = &NAT_AT(game_car, arg0);
    CarSlot *node = &car_slot_table(arg0)[14];     /* slot 14 of the car's 24-byte slot table at +272: callback +628, handle +614, index +616 */

    node->cb = pp_car_draw_cb;
    node->handle = (s16)slot->model_nodes[0];
    node->index = arg0;
    scene_node_show((s32)node->handle, 0, 15);
    if (NAT_AT(cars, arg0).car_type == 2) {
        slot->model_nodes[2] = scene_node_create_owned((s32)texframes[214].res_id, 15, -1, 270336, (s32)arg0, -1, 1);
        car->flame_scale[1] = 0.25f;
        slot->model_nodes[3] = scene_node_create_owned((s32)texframes[215].res_id, 15, -1, 270336, (s32)arg0, -1, 1);
        car->flame_scale[2] = 0.5f;
        slot->model_nodes[1] = scene_node_create_owned((s32)texframes[213].res_id, 15, -1, 270336, (s32)arg0, -1, 1);
        car->flame_scale[0] = 0.25f;
    }
    if ((game_mode == 6 || game_mode == 4) && num_humans >= 3) {
        scene_node_hide(slot->node, 1, 15);
    }
}

PPRet pp_thunk_car_slot_nodes_init(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_car_slot_nodes_init((s16)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_car_slot_nodes_init = { "car_slot_nodes_init", 0x800AF690u, "i", 'v', 32, pp_thunk_car_slot_nodes_init, 'g' };

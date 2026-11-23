/*
 * car_slot_nodes_init — sets up the scene nodes of one car slot.
 *
 * Takes a car slot index. The car's draw callback, the slot's root node and the slot index go into entry 14 of the car's slot table,
 * and the root node is shown. A car of type 2 also gets three flame model nodes (texframes 213, 214, 215), owned by the slot, with
 * flame scales 0.25, 0.5 and 0.25. In game mode 4 or 6 with three or more human players the slot's hidden node is hidden. A slot
 * outside the six is a fault. The draw callback is still a ROM code id until its function is converted.
 *
 * ROM: 0x800AF690 (436 bytes)
 */
#include "render/car_native.h"
void scene_node_show(s32 node, s32 mode, u32 views);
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

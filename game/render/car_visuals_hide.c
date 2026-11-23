/*
 * car_visuals_hide — hides a car's visuals and releases its slots.
 *
 * If the car has a scene node (car+244 not negative) it hides the player's
 * main scene object, then goes through the 21 slots from car+272: a slot with
 * a callback has it called with op 0 (as anim_state_update does to hide
 * itself); one without a callback but with a valid handle gets that node
 * hidden and the handle set to -1. Despite the name nothing is drawn.
 *
 * ROM: 0x800B1F30 (220 bytes)
 
 *
 * dc-direct: 0x8008AE8C=render/scene_node_hide.c, 0x8008D120=objects/car_shadow_quad_update.c, 0x8008C884=race/rf_quad.c, 0x80093B20=render/car_draw_cb.c, 0x8038AA8C=battle/src/battle_hud3.c, 0x8008B964=physics/car_spark_bottom_update.c, 0x8008BA84=physics/car_spark_update_tire2.c, 0x8008BB8C=physics/car_spark_update_tire0.c, 0x8008BC94=physics/car_spark_update_tire3.c, 0x8008BD9C=physics/car_spark_update_tire1.c, 0x8008BEA4=render/car_light_tex_select.c, 0x8008D93C=render/anim_state_update.c, 0x80091874=objects/car_anim_slot_update.c, 0x800924F4=render/car_visuals_update.c
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "car_native.h"

void scene_node_hide(s32 node, s32 mode, u32 views);
void car_visuals_hide(s16 car);

/* Hides the scene objects of car `car` when it has a pose node: the player's main object, then each of the 21 slots, through its callback
 * (called with the slot and op 0) or, with no callback, by hiding its node and dropping the handle. */
void car_visuals_hide(s16 car)
{
    CarSlot *slots;
    s32 k;

    if (NAT_AT(game_car, car).objnum < 0)
        return;
    slots = car_slot_table(car);
    scene_node_hide(NAT_AT(car_part_slots, car).model_nodes[0], 2, 15);
    for (k = 0; k < CAR_SLOT_COUNT; k++) {
        if (slots[k].cb != NULL) {
            slots[k].cb(&slots[k], 0);
        } else if (slots[k].handle >= 0) {
            scene_node_hide(slots[k].handle, 1, 15);
            slots[k].handle = -1;
        }
    }
}

PPRet pp_thunk_car_visuals_hide(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    car_visuals_hide((s16)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_car_visuals_hide = { "car_visuals_hide", 0x800B1F30u, "i", 'v', 32, pp_thunk_car_visuals_hide, 'g' };

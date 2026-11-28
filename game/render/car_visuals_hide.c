/*
 * car_visuals_hide — hides a car's visuals and releases its slots.
 *
 * If the car has a scene node (objnum not negative) it hides the player's main scene object, then goes through the 21 slots of the car's slot
 * table: a slot with a callback has it called with op 0 (as anim_state_update does to hide itself); one without a callback but with a valid
 * handle gets that node hidden and the handle set to -1. Despite the name nothing is drawn.
 *
 * ROM: 0x800B1F30 (220 bytes)
 *
 */
#include "native/types.h"
#include "car_native.h"

void scene_node_hide(s32 node, s32 mode, u32 views);

/* Hides the scene objects of car `car` when it has a pose node: the player's main object, then each of the 21 slots, through its callback
 * (called with the slot and op 0) or, with no callback, by hiding its node and dropping the handle. */
void car_visuals_hide(s16 car)
{
    CarSlot *slots;
    s32 k;

    if (ARRAY_AT(game_car, car).objnum < 0)
        return;
    slots = car_slot_table(car);
    scene_node_hide(ARRAY_AT(car_part_slots, car).model_nodes[0], 2, 15);
    for (k = 0; k < CAR_SLOT_COUNT; k++) {
        if (slots[k].cb != NULL) {
            slots[k].cb(&slots[k], 0);
        } else if (slots[k].handle >= 0) {
            scene_node_hide(slots[k].handle, 1, 15);
            slots[k].handle = -1;
        }
    }
}

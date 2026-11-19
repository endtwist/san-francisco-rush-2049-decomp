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
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "car_native.h"
#include "rom_calls.h"
#undef car_visuals_hide   /* rom_calls.h names the registry call; this file defines the function */

void car_visuals_hide(s16 car);

/* Hides the scene objects of car `car` when it has a pose node: the player's main object, then each of the 21 slots, through its callback
 * (called with the slot and op 0) or, with no callback, by hiding its node and dropping the handle. */
void car_visuals_hide(s16 car)
{
    CarSlot *slots;
    s32 k;

    if (NAT_AT(game_car, car).model_F4 < 0)
        return;
    slots = car_slot_table(car);
    scene_node_hide(NAT_AT(car_part_slots, car).id_0[0], 2, 15);
    for (k = 0; k < CAR_SLOT_COUNT; k++) {
        if (slots[k].cb != 0) {
            pp_call_i(slots[k].cb, "ii", "indirect", 2, pp_ai(nat_map_n64(&slots[k])), pp_ai(0));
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

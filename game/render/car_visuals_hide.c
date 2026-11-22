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
 * dc-direct: 0x8008AE8C=render/scene_node_hide.c, 0x8008B964=physics/car_spark_bottom_update.c, 0x8008BA84=physics/car_spark_update_tire2.c, 0x8008BB8C=physics/car_spark_update_tire0.c, 0x8008BC94=physics/car_spark_update_tire3.c, 0x8008BD9C=physics/car_spark_update_tire1.c, 0x8008BEA4=render/car_light_tex_select.c, 0x8008D93C=render/anim_state_update.c, 0x80091874=objects/car_anim_slot_update.c, 0x800924F4=render/car_visuals_update.c
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "car_native.h"
#include "rom_calls.h"
#undef car_visuals_hide   /* rom_calls.h names the registry call; this file defines the function */
#undef scene_node_hide    /* the converted function, called directly */

void scene_node_hide(s32 node, s32 mode, u32 views);

/* a slot callback: gets its slot and the op (0 hides) */
typedef void (*CarSlotFn)(CarSlot *slot, s16 op);

void pp_car_spark_update_tire0(CarSlot *slot, s16 enable);
void pp_car_spark_update_tire1(CarSlot *slot, s16 enable);
void pp_car_spark_update_tire2(CarSlot *slot, s16 enable);
void pp_car_spark_update_tire3(CarSlot *slot, s16 enable);
void pp_car_spark_bottom_update(CarSlot *slot, s16 enable);
void car_light_tex_select(const CarSlot *slot, s16 flag);
void pp_anim_state_update(CarSlot *v, s16 op);
void pp_car_visuals_update(CarSlot *v, s16 op);
void car_anim_slot_update(CarSlot *record, s16 mode);
void car_visuals_hide(s16 car);

/* The callback word of a car slot is the ROM address of one of the slot functions (the writers: car_part_slots_init, car_scene_slots_init,
 * car_trail_slot_init, car_anim_slot_init); the native call is through the function of that address. */
static CarSlotFn car_slot_callback(u32 rom)
{
    switch (rom) {
    case 0x8008B964u: return pp_car_spark_bottom_update;
    case 0x8008BA84u: return pp_car_spark_update_tire2;
    case 0x8008BB8Cu: return pp_car_spark_update_tire0;
    case 0x8008BC94u: return pp_car_spark_update_tire3;
    case 0x8008BD9Cu: return pp_car_spark_update_tire1;
    case 0x8008BEA4u: return (CarSlotFn)car_light_tex_select;
    case 0x8008D93Cu: return pp_anim_state_update;
    case 0x80091874u: return car_anim_slot_update;
    case 0x800924F4u: return pp_car_visuals_update;
    default:
        pp_fault("car slot callback outside the known set", rom);
        return NULL;
    }
}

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
            car_slot_callback(slots[k].cb)(&slots[k], 0);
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

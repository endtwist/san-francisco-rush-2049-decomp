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

void pp_car_spark_update_tire0(CarSlot *slot, s16 enable);
void pp_car_spark_update_tire1(CarSlot *slot, s16 enable);
void pp_car_spark_update_tire2(CarSlot *slot, s16 enable);
void pp_car_spark_update_tire3(CarSlot *slot, s16 enable);
void pp_car_spark_bottom_update(CarSlot *slot, s16 enable);
void car_light_tex_select(const CarSlot *slot, s16 flag);
void pp_anim_state_update(CarSlot *v, s16 op);
void pp_car_visuals_update(CarSlot *v, s16 op);
void car_anim_slot_update(CarSlot *record, s16 mode);
void car_shadow_quad_update(CarSlot *v, s16 op);
void rf_car_quad(CarSlot *task, s32 op);
void pp_car_draw_cb(CarSlot *ent, s16 alive);
void battle_player_hud(CarSlot *rec, s32 alive);
void car_visuals_hide(s16 car);

/* Runs the callback of a car slot. The callback word is one of the CAR_CB_ values (the writers: car_part_slots_init, car_scene_slots_init,
 * car_trail_slot_init, car_anim_slot_init, car_models_quads_create, car_slot_nodes_init, battle_hud_attach); any other value is a fault. */
void car_slot_callback_run(CarSlot *slot, s16 op)
{
    switch (slot->cb) {
    case CAR_CB_SPARK_BOTTOM: pp_car_spark_bottom_update(slot, op); break;
    case CAR_CB_SPARK_TIRE2: pp_car_spark_update_tire2(slot, op); break;
    case CAR_CB_SPARK_TIRE0: pp_car_spark_update_tire0(slot, op); break;
    case CAR_CB_SPARK_TIRE3: pp_car_spark_update_tire3(slot, op); break;
    case CAR_CB_SPARK_TIRE1: pp_car_spark_update_tire1(slot, op); break;
    case CAR_CB_LIGHT_TEX: car_light_tex_select(slot, op); break;
    case CAR_CB_ANIM_STATE: pp_anim_state_update(slot, op); break;
    case CAR_CB_SHADOW_QUAD: car_shadow_quad_update(slot, op); break;
    case CAR_CB_PEER_QUAD: rf_car_quad(slot, op); break;
    case CAR_CB_DRAW: pp_car_draw_cb(slot, op); break;
    case CAR_CB_ANIM_SLOT: car_anim_slot_update(slot, op); break;
    case CAR_CB_VISUALS_UPDATE: pp_car_visuals_update(slot, op); break;
    case CAR_CB_BATTLE_HUD: battle_player_hud(slot, op); break;
    default:
        pp_fault("car slot callback outside the known set", slot->cb);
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
            car_slot_callback_run(&slots[k], 0);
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

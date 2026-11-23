/*
 * car_effects_update — per-frame effects of one car.
 *
 * Sets crash_effect_early when the race clock value (rdptime scaled by 64/3000) is below a
 * threshold, chosen from three floats according to the 50.0 constant ticks_per_sec and the
 * player count. Then it starts crash_effect_spawn for the car's four wheels (the wheel's
 * effect state 2, or the matching car flag bit) and for flag bits 0x60 (kind 4). It then calls
 * the car's callback slots (21 entries of 24 bytes) that have a function set, and finishes
 * with car_skids_update.
 *
 * dc-vary: 8002AFB4=42480000,80124F70=0000002F,80123C10=3F800000; 8002AFB4=41F00000,8014A108=00020000,80124F70=0000002F,80123C14=3F800000; 8002AFB4=41F00000,8014A108=00010000,80124F70=0000002F,80123C18=3F800000
 *   (forced variants: the race clock value (47 * 64 / 3000 = 1) exactly at the threshold of each of the three branches: 50 ticks, two or more humans, fewer)
 *
 * ROM: 0x800B0180 (848 bytes)
 * Native: the car is player, its model cars[player] (the four effect states are the halfwords from sviscode, checked by crash_effect.c)
 * and its game record game_car[player], whose 21 scene-node slots are the CarSlot table of the car (car_native.h). crash_effect_spawn
 * (converted) and car_skids_update are direct calls. The slot callback word is a game function address set by the slot initialisers (car_scene_slots_init,
 * car_trail_slot_init, car_anim_slot_init, car_part_slots_init, car_models_quads_create, car_slot_nodes_init, battle_hud_attach); the set is closed, so the
 * word is looked up in a table of the thirteen native callbacks (all take the slot and the operation 1) and called through the typed pointer.
 */
#include <stddef.h>
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_idx.h"
#include "native/nat_bounds.h"
#include "native/nat_stage.h"
#include "render/car_native.h"
#include "crash/crash.h"
void car_skids_update(s32 slot);

/* the slot callbacks: void fn(CarSlot *slot, s16 op) */
typedef void (*CarSlotFn)(CarSlot *slot, s16 op);
void pp_car_spark_bottom_update(CarSlot *slot, s16 enable);
void pp_car_spark_update_tire0(CarSlot *slot, s16 enable);
void pp_car_spark_update_tire1(CarSlot *slot, s16 enable);
void pp_car_spark_update_tire2(CarSlot *slot, s16 enable);
void pp_car_spark_update_tire3(CarSlot *slot, s16 enable);
void car_light_tex_select(const CarSlot *slot, s16 flag);
void rf_car_quad(CarSlot *task, s32 a1);
void car_shadow_quad_update(CarSlot *v, s16 op);
void pp_anim_state_update(CarSlot *v, s16 op);
void car_anim_slot_update(CarSlot *record, s16 mode);
void pp_car_visuals_update(CarSlot *v, s16 op);
void pp_car_draw_cb(CarSlot *ent, s16 alive);
void battle_player_hud(CarSlot *rec, s32 alive);

static void light_tex_select_cb(CarSlot *slot, s16 op) { car_light_tex_select(slot, op); }
static void car_quad_cb(CarSlot *slot, s16 op) { rf_car_quad(slot, op); }
static void battle_hud_cb(CarSlot *slot, s16 op) { battle_player_hud(slot, op); }

static const struct { u32 rom; CarSlotFn fn; } slot_callbacks[] = {
    { 0x8008B964u, pp_car_spark_bottom_update },
    { 0x8008BA84u, pp_car_spark_update_tire2 },
    { 0x8008BB8Cu, pp_car_spark_update_tire0 },
    { 0x8008BC94u, pp_car_spark_update_tire3 },
    { 0x8008BD9Cu, pp_car_spark_update_tire1 },
    { 0x8008BEA4u, light_tex_select_cb },
    { 0x8008C884u, car_quad_cb },
    { 0x8008D120u, car_shadow_quad_update },
    { 0x8008D93Cu, pp_anim_state_update },
    { 0x80091874u, car_anim_slot_update },
    { 0x800924F4u, pp_car_visuals_update },
    { 0x80093B20u, pp_car_draw_cb },
    { 0x8038AA8Cu, battle_hud_cb },
};

/* the native function of a slot callback word */
static CarSlotFn slot_callback_fn(u32 rom)
{
    u32 i;

    for (i = 0; i < sizeof slot_callbacks / sizeof slot_callbacks[0]; i++)
        if (slot_callbacks[i].rom == rom)
            return slot_callbacks[i].fn;
    pp_fault("car_effects_update: slot callback is not a game function of the slot set", rom);
    return NULL;
}

void pp_car_effects_update(s16 player);

_Static_assert(offsetof(Car, sviscode_3) == offsetof(Car, sviscode) + 3 * sizeof(u16), "the effect states are not four consecutive halfwords");

#define SPAWN(player, type, alt) crash_effect_spawn((player), (type), (alt), NULL)

/* cpak_read @ 0x800B0180 */
void pp_car_effects_update(s16 player_w)
{
    s32 player = (s32)nat_idx(player_w, 6);
    const CarData *car = &game_car[player];
    const Car *model = &cars[player];
    const u16 *effects = &model->sviscode[0];
    CarSlot *callback = car_slot_table(player);
    f32 elapsed;
    s16 i;

    elapsed = (f32)((u64)rdptime * (u64)64 / 3000);
    if (ticks_per_sec == 5.0e1f) {
        crash_effect_early = (s8)(elapsed < unk_80123C10);
    } else if (num_humans >= 2) {
        crash_effect_early = (s8)(elapsed < unk_80123C14);
    } else {
        crash_effect_early = (s8)(elapsed < unk_80123C18);
    }
    if (car->flags_E8 & 96)
        SPAWN(player_w, 4, 0);
    if (effects[0] == 2)
        SPAWN(player_w, 0, 1);
    else if (car->flags_E8 & 262144)
        SPAWN(player_w, 0, 0);
    if (effects[1] == 2)
        SPAWN(player_w, 1, 1);
    else if (car->flags_E8 & 524288)
        SPAWN(player_w, 1, 0);
    if (effects[2] == 2)
        SPAWN(player_w, 2, 1);
    else if (car->flags_E8 & 65536)
        SPAWN(player_w, 2, 0);
    if (effects[3] == 2)
        SPAWN(player_w, 3, 1);
    else if (car->flags_E8 & 131072)
        SPAWN(player_w, 3, 0);
    for (i = 0; i < CAR_SLOT_COUNT; i++, callback++) {
        if (callback->cb != 0)
            slot_callback_fn(callback->cb)(callback, 1);
    }
    car_skids_update((s32)player_w);
}

PPRet pp_thunk_car_effects_update(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    pp_car_effects_update((s16)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_car_effects_update = { "car_effects_update", 0x800B0180u, "i", 'v', 32, pp_thunk_car_effects_update, 'g' };

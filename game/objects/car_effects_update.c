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
 * (converted) is called directly in the end state; the slot callbacks and car_skids_update are registry calls.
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
#include "rom_calls.h"
#undef car_skids_update   /* the converted function, called directly */
void car_skids_update(s32 slot);

void pp_car_effects_update(s16 player);

_Static_assert(offsetof(Car, sviscode_3) == offsetof(Car, sviscode) + 3 * sizeof(u16), "the effect states are not four consecutive halfwords");

/* the registry call or, at the switch, the direct call of crash_effect_spawn */
#define SPAWN(player, type, alt) NAT_CALL(rom_crash_effect_spawn((player), (type), (alt), 0), (crash_effect_spawn)((player), (type), (alt), NULL))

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
            pp_call_v(callback->cb, "ii", "indirect", 2, pp_ai(nat_map_n64(callback)), pp_ai(1));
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

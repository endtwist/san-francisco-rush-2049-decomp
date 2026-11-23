/*
 * car_scene_slots_init — sets up a car's sound and animation slots.
 *
 * Calls pp_car_slot_nodes_init(slot) and car_part_slots_init(slot). When debug_flags &
 * 8 is clear, or the Expansion Pak flag at 0x80156994 is non-zero, the two
 * trail slots (car_trail_slot_init, idx 0 and 1) and the two animation slots
 * (car_anim_slot_init, idx 0 and 1) are set up; game_mode 6 also calls
 * func_8038c910. If byte 0x8014978C is 3 or 5, two 8 x u16 tables (0x8011B58C,
 * 0x8011B5AC) are copied to +320 and +336 of the block at *(0x8013FEF4 + slot *
 * 24). Finally the car's callback slots (car + 272, 24 bytes each) are filled:
 * slot 0 gets the callback 0x8008BEA4, slots 6..9 get 0x8008D93C with index i,
 * time 0x801543CC and handle from the slot's table at 0x80139320 + slot * 64 +
 * 28.
 *
 * The two slot initialisers leave the callback at 0 in game_mode 2 and 6 and
 * for a player whose HUD record (0x8014A250 + slot * 2056) has a non-zero s16
 * at +1994. Otherwise each stores its callback (trail 0x800924F4, animation
 * 0x80091874), creates a scene node from the texture table at 0x801427C0 and
 * hides it; the trail slot also positions the node at a height from 0x8011B4B8
 * and calls car_vis_flag_clear.
 *
 * ROM: 0x800B0C48 (600 bytes)
 * ROM: 0x800B08FC (396 bytes)  car_anim_slot_init
 * ROM: 0x800B0A88 (448 bytes)  car_trail_slot_init
 *
 * Native: the car's slot table is car_slot_table(slot) (car_native.h: slot 0, the voice slots 6 to 9), the block behind the model slot
 * pointer a CarModelBuf (car_model_slots[3 + slot].data: the two tables are its `v` and the first eight words of `palette_hi`), the slot
 * table of the part records car_part_slots[slot].details_1C_. The two slot initialisers, car_slot_nodes_init, car_part_slots_init and battle_hud_attach (the
 * battle overlay's func_8038C910) are called directly. A slot above the six cars is a fault.
 *
 * dc-direct: 0x800B0A88=render/car_trail_slot_init.c, 0x800B08FC=render/car_anim_slot_init.c
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "render/car_native.h"

void pp_car_scene_slots_init(s16 slot);
void pp_car_slot_nodes_init(s16 slot);     /* save/car_slot_nodes_init.c */
void car_part_slots_init(s16 slot);        /* render/car_part_slots_init.c */
void battle_hud_attach(s32 player);        /* battle/battle_hud_attach.c (the battle overlay) */
void pp_car_trail_slot_init(s16 slot, s16 idx);
void pp_car_anim_slot_init(s16 slot, s16 idx);

/* car_scene_slots_init @ 0x800B0C48 */
void pp_car_scene_slots_init(s16 slot)
{
    CarSlot *table = car_slot_table(slot);
    CarModelBuf *dst;
    s16 i;
    s32 t;

    pp_car_slot_nodes_init(slot);
    car_part_slots_init(slot);
    t = gstate & 8;
    if (t == 0 || (t != 0 && expansion_pak != 0)) {
        pp_car_trail_slot_init(slot, 0);
        pp_car_trail_slot_init(slot, 1);
        pp_car_anim_slot_init(slot, 0);
        pp_car_anim_slot_init(slot, 1);
    }
    if (game_mode == 6) {
        battle_hud_attach(slot);
    }
    dst = NAT_AT(car_model_slots, 3 + slot).data;
    if (track_index == 3 || track_index == 5) {
        for (i = 0; i < 8; i++) {
            dst->v[i] = car_light_tex_mid[i];
            dst->palette_hi[i] = car_light_palette_night[i];
        }
    }
    table[0].cb = car_light_tex_select_cb;
    table[0].index = slot;
    i = 0;
    do {
        table[6 + i].state = i;
        table[6 + i].cb = pp_anim_state_update;
        table[6 + i].index = slot;
        table[6 + i].idx = 0;
        table[6 + i].time = race_clock;
        table[6 + i].handle = (s16)NAT_AT(car_part_slots, slot).details_1C_[i];
        i++;
    } while (i < 4);
}

PPRet pp_thunk_car_scene_slots_init(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_car_scene_slots_init((s16)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_car_scene_slots_init = { "car_scene_slots_init", 0x800B0C48u, "i", 'v', 32, pp_thunk_car_scene_slots_init, 'g' };

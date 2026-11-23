/*
 * car_scene_slots_init — sets up a car's sound and animation slots.
 *
 * Calls car_slot_nodes_init(slot) and car_part_slots_init(slot). When gstate bit 8 is clear, or expansion_pak is non-zero, the two trail slots
 * (car_trail_slot_init, idx 0 and 1) and the two animation slots (car_anim_slot_init, idx 0 and 1) are set up; game_mode 6 also attaches the
 * battle HUD (battle_hud_attach). If track_index is 3 or 5, the two light tables car_light_tex_mid and car_light_palette_night are copied into the
 * car's model buffer (its `v` and the first eight words of `palette_hi`). Finally the car's callback slots (car_slot_table(slot)) are filled:
 * slot 0 gets car_light_tex_select_cb, slots 6..9 get pp_anim_state_update with index i, time race_clock and the handle of the part slot's
 * node i.
 *
 * The two slot initialisers leave the callback unset in game_mode 2 and 6 and for a player whose HUD record has a non-zero field there.
 * Otherwise each stores its callback, creates a scene node from the texture table and hides it; the trail slot also positions the node at a
 * height from car_trail_offset and calls car_vis_flag_clear.
 *
 * ROM: 0x800B0C48 (600 bytes)
 * ROM: 0x800B08FC (396 bytes)  car_anim_slot_init
 * ROM: 0x800B0A88 (448 bytes)  car_trail_slot_init
 *
 * dc-direct: 0x800B0A88=render/car_trail_slot_init.c, 0x800B08FC=render/car_anim_slot_init.c
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "render/car_native.h"

void pp_car_slot_nodes_init(s16 slot);     /* save/car_slot_nodes_init.c */
void car_part_slots_init(s16 slot);        /* render/car_part_slots_init.c */
void battle_hud_attach(s32 player);        /* battle/battle_hud_attach.c (the battle overlay) */
void pp_car_trail_slot_init(s16 slot, s16 idx);
void pp_car_anim_slot_init(s16 slot, s16 idx);

void pp_car_scene_slots_init(s16 slot)
{
    CarSlot *table = car_slot_table(slot);
    CarModelBuf *dst;
    s16 i;

    pp_car_slot_nodes_init(slot);
    car_part_slots_init(slot);
    if ((gstate & 8) == 0 || expansion_pak != 0) {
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
    for (i = 0; i < 4; i++) {
        table[6 + i].state = i;
        table[6 + i].cb = pp_anim_state_update;
        table[6 + i].index = slot;
        table[6 + i].idx = 0;
        table[6 + i].time = race_clock;
        table[6 + i].handle = (s16)NAT_AT(car_part_slots, slot).details_1C_[i];
    }
}

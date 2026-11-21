/*
 * update_model — per-frame update of one car (index in s4).
 *
 * The game record (game_car[index]) points at a human player's control record through pl_input;
 * null means the car is AI driven.
 * A car whose record state (pl_excluded) is 1 and that has stopped or is flagged
 * inactive is retired: the state becomes 2, its list entries are removed
 * (AI cars are shifted out of the AI list) and the function
 * returns. Otherwise it runs crash_wreck_timer and
 * check_if_finished_resurrecting, resets sound and state through
 * car_sound_reset and race_car_reset, and scales the factor at +1816.
 * While the car is in a respawn flight (respawn >= 0) it calls
 * update_resurrecting_car; otherwise, when the car is active (selected), it runs sym
 * (preceded by ai_drive for AI cars) and for players derives a level from the
 * motion sums and stores it in the player's pak request byte. Both paths end with race_car_snapshot. It then updates car sounds
 * (except for non-zero net nodes in mode 2), sets the appearance bits, and
 * makes the car collidable again after a grace period (5 seconds, or k_car.collidable_grace_modes_5_6 in modes 5 and 6).
 *
 * ROM: 0x800E56F8 (1436 bytes)
 * Native: the car is cars[index] (Car), its game record game_car[index] (CarData); the callees that are converted are called directly in
 * the end state and replayed as registry calls under the harness. In game mode 2 a net player's slot node (the word the table at 0x80152698
 * holds for the car's slot) leads through three pointer words to a signed byte: no session reaches it and no record type is evidenced
 * for the nodes, so that chain is read through the address map (nat_peek_u32) and stays untyped.
 */
#include <math.h>
#include <string.h>
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_idx.h"
#include "native/nat_bounds.h"
#include "native/nat_stage.h"
#include "rom_calls.h"

#undef crash_wreck_timer
#undef race_car_snapshot
#undef race_car_reset
#undef ai_drive

void pp_update_model(s32 index);
void (crash_wreck_timer)(s32 index);
void pp_check_if_finished_resurrecting(Car *car);
void pp_car_sound_reset(s16 arg0);
void (race_car_reset)(s32 action_w, s32 index_w);
void (update_resurrecting_car)(Car *m);
void (sym)(Car *car);
void (ai_drive)(Car *car);
void (race_car_snapshot)(s32 car_index, s32 unused);
void pp_car_sound_update(Car *model);

#define SLOT_TABLE 0x80152698u   /* the net players' slot nodes, one word per slot (no model member past the first) */

/* the bits of a float, as the registry passes it through an integer argument */
static s32 f32_bits(f32 f)
{
    s32 w;

    memcpy(&w, &f, sizeof w);
    return w;
}

/* game mode 2: the net player's slot node, when there is one, leads through three pointer words to a signed byte at +5; the player's level is only
 * derived when there is no node or that byte is negative */
static int net_slot_free(s32 slot)
{
    u32 node = nat_peek_u32(SLOT_TABLE + 4u * (u32)nat_idx(slot, 6));
    u32 a;
    u32 b;
    u32 c;

    if (node == 0)
        return 1;
    a = nat_peek_u32(node + 0);
    b = nat_peek_u32(a + 40);
    c = nat_peek_u32(b + 0);
    return (s8)((nat_peek_u32(c + 4) >> 16) & 0xFFu) < 0;
}

/* the level a human player's car gets from its motion (the pak request byte) */
static void player_level_set(Car *car, CarData *rec, PlayerRec *pl)
{
    s32 var_a0 = pp_f2i_s32((fabsf(car->F_x_10) + fabsf(car->F_y)) + fabsf(car->F_z));
    s32 level = 0;
    s8 ctrl;

    if (game_mode == 6) {
        var_a0 = pp_div_s32(var_a0, 2);
        if (rec->clear == 1) {
            var_a0 = var_a0 + 100000;
        } else {
            s32 scaled = rec->pl_last_hit * 100000;

            rec->pl_last_hit = 0;
            var_a0 = var_a0 + pp_div_s32(scaled, 800);
        }
    }
    while (level < 36 && var_a0 >= unk_801163F8[level])
        level++;
    ctrl = (s8)pl->handle_48->object->ctrl[10];   /* the player's profile slot: ctrl byte 10 */
    if (ctrl == 0) {
        level = 0;
    } else if (ctrl == 1) {
        level = level - 4;
        if (level < 0)
            level = 0;
    }
    NAT_AT(paks, pl->port).request = (s8)level;
}

void pp_update_model(s32 index)
{
    s32 i = (s32)nat_idx(index, 6);
    CarData *rec = &game_car[i];
    PlayerRec *pl = rec->pl_input;
    Car *car = &cars[i];

    if (rec->pl_excluded == 1 && (car->magvel_3F0 < 5.0f || car->selected == 0)) {
        rec->pl_excluded = 2;
        rec->clear = 0;
        car->enabled = 0;
        car->selected = 0;
        car->magvel_3F0 = 0.0f;
        if (pl != NULL) {
            if (track_801527A4.sched_row >= 7)
                track_801527A4.sched_row = (s16)(track_801527A4.sched_row - 7);
            NAT_AT(paks, pl->port).request = 0;
            return;
        }
        {
            s32 idx = track_801527A4.ai_cursor;
            s32 last = ai_count - 1;

            for (; idx < last; idx++)
                NAT_AT(ai_list, idx).car_index_0 = NAT_AT(ai_list, idx + 1).car_index_0;
            ai_count = (s16)last;
            track_801527A4.ai_cursor = (s16)(track_801527A4.ai_cursor - 1);
            track_801527A4.sched_row = (s16)(track_801527A4.sched_row - 1);
        }
        return;
    }
    NAT_CALL(rom_crash_wreck_timer((s16)i), (crash_wreck_timer)((s16)i));
    NAT_CALL(check_if_finished_resurrecting(nat_map_n64(car)), pp_check_if_finished_resurrecting(car));
    if (rec->clear == 2 && rec->pl_excluded <= 0) {
        NAT_CALL(car_sound_reset((s16)i), pp_car_sound_reset((s16)i));
        NAT_CALL(rom_race_car_reset(2, (s16)i), (race_car_reset)(2, (s16)i));
    } else if (car->enabled != 0 && rec->pl_excluded >= 2) {
        car->enabled = 0;
    }
    {
        f32 factor = (car->scale * car->time_boost) * ((f32)car->roadboost * k_car.roadboost_scale + 1.0f);

        car->time_fudge_7F4_ = factor;
        car->fastin_modeltime = car->fastin_modeltime * factor;
    }
    if (car->respawn >= 0) {
        NAT_CALL(update_resurrecting_car(nat_map_n64(car)), (update_resurrecting_car)(car));
        if (pl != NULL && (gstate & 4194304))
            NAT_AT(paks, pl->port).request = 0;
        NAT_CALL(rom_race_car_snapshot(i, f32_bits(car->clock)), (race_car_snapshot)(i, f32_bits(car->clock)));
    } else if (car->selected != 0) {
        if (pl != NULL) {
            NAT_CALL(sym(nat_map_n64(car)), (sym)(car));
            if ((gstate & 4194304) && (game_mode != 2 || net_slot_free(car->slot_7C6)))
                player_level_set(car, rec, pl);
        } else {
            NAT_CALL(rom_ai_drive(nat_map_n64(car)), (ai_drive)(car));
            NAT_CALL(sym(nat_map_n64(car)), (sym)(car));
        }
        NAT_CALL(rom_race_car_snapshot(i, f32_bits(car->clock)), (race_car_snapshot)(i, f32_bits(car->clock)));
    }
    if (game_mode != 2 || car->slot_7C6 == 0)
        NAT_CALL(car_sound_update(nat_map_n64(car)), pp_car_sound_update(car));
    if (car->enabled != 0) {
        car->flags = car->flags | 112;
    } else {
        u32 v = car->flags;

        if (!(v & 16))
            car->flags = v & ~96u;
    }
    if (car->done_b == 0) {
        f32 var_f0;
        u8 kind;

        if (car->respawn >= 0) {
            var_f0 = 0.0f;
            rec->collide_time_30C_ = car->clock;
        } else {
            var_f0 = car->clock - rec->collide_time_30C_;
        }
        /* (game_mode != 6 || game_mode != 5) is always true */
        if ((race_over.unk_0_0 != 0 || var_f0 >= 5.0f || ((game_mode == 6 || game_mode == 5) && k_car.collidable_grace_modes_5_6 < var_f0)) &&
            ((kind = NAT_AT(slots, car->slot_7C6).kind_7) == 0 || kind == 6)) {
            car->done_a = 1;
            car->done_b = 1;
            rec->collide_time_30C_ = 0.0f;
        }
    }
}

PPRet pp_thunk_update_model(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    pp_update_model((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_update_model = { "update_model", 0x800E56F8u, "i", 'v', 32, pp_thunk_update_model, 'g' };

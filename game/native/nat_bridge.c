/*
 * nat_bridge.c -- the race and car state the Mac bridge reports, read from (and a few writes into) the native records. See nat_bridge.h.
 */
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "pp_rt.h"
#include "native/nat_idx.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bridge.h"

#define BRIDGE_MAX_CARS 8

_Static_assert(sizeof(Car) + sizeof(CarData) <= NAT_BRIDGE_CAR_STATE_MAX, "NAT_BRIDGE_CAR_STATE_MAX holds a car and its race record");
#define CP_COUNT ((s32)(sizeof checkpoints / sizeof checkpoints[0]))
#define SLOT_COUNT ((s32)(sizeof slots / sizeof slots[0]))
#define GAME_CAR_COUNT ((s32)(sizeof game_car / sizeof game_car[0]))
#define CAR_COUNT ((s32)(sizeof cars / sizeof cars[0]))

int nat_bridge_num_cars(void)
{
    int n = (s8)num_cars;
    return n < 0 ? 0 : (n > BRIDGE_MAX_CARS ? BRIDGE_MAX_CARS : n);
}

int nat_bridge_player_car(void)
{
    return players[0].raw_0;
}

void nat_bridge_car(int i, NatBridgeCar *o)
{
    const Car *car;
    int slot;

    memset(o, 0, sizeof *o);
    if (i < 0 || i >= CAR_COUNT)
        return;
    car = &cars[i];
    o->pos[0] = car->RWR[0];
    o->pos[1] = car->RWR[1];
    o->pos[2] = car->RWR[2];
    o->vel[0] = car->RWV_x_220;
    o->vel[1] = car->RWV_y;
    o->vel[2] = car->RWV_z_228;
    o->M[0] = car->UV_00_2EC;
    o->M[1] = car->UV_01;
    o->M[2] = car->UV_02_2F4;
    o->M[3] = car->UV_10;
    o->M[4] = car->UV_11_2FC;
    o->M[5] = car->UV_12;
    o->M[6] = car->UV_20_304;
    o->M[7] = car->UV_21;
    o->M[8] = car->UV_22_30C;
    o->speed = sqrtf(o->vel[0] * o->vel[0] + o->vel[1] * o->vel[1] + o->vel[2] * o->vel[2]);
    o->rpm = car->rpm;
    o->gear = car->gear_730;
    o->steer = car->steer;
    o->gas = car->gas;
    o->brake = car->brake_728;
    o->lap = car->laps_7E8;
    o->next_cp = car->next_cp;
    o->kind = car->kind;
    slot = car->slot_7C6;
    if (slot >= 0 && slot < GAME_CAR_COUNT) {
        const CarData *record = &game_car[slot];

        o->place = record->place_EE;
        o->finished = record->place_locked_EF;
        o->finish_time = record->fintime;
        o->race_dist = record->distance_100;
    }
}

void nat_bridge_place_car(int i, const float pos[3], const float M[9])
{
    Car *car;

    if (i < 0 || i >= CAR_COUNT)
        return;
    car = &cars[i];
    car->RWR[0] = pos[0];
    car->RWR[1] = pos[1];
    car->RWR[2] = pos[2];
    car->lastRWR_x_238 = pos[0];
    car->lastRWR_y = pos[1];
    car->lastRWR_z_240 = pos[2];
    car->RWV_x_220 = 0.0f;
    car->RWV_y = 0.0f;
    car->RWV_z_228 = 0.0f;
    car->V_x_40 = 0.0f;
    car->V_y = 0.0f;
    car->V_z_48 = 0.0f;
    car->W_x = 0.0f;
    car->W_y_50 = 0.0f;
    car->W_z = 0.0f;
    car->UV_00_2EC = M[0];
    car->UV_01 = M[1];
    car->UV_02_2F4 = M[2];
    car->UV_10 = M[3];
    car->UV_11_2FC = M[4];
    car->UV_12 = M[5];
    car->UV_20_304 = M[6];
    car->UV_21 = M[7];
    car->UV_22_30C = M[8];
}

float nat_bridge_race_time(void) { return race_clock; }

int nat_bridge_laps_to_win(void) { return total_laps; }

void nat_bridge_set_laps_to_win(int n) { total_laps = (s16)n; }

int nat_bridge_num_checkpoints(void) { return cp_hdr.count; }

void nat_bridge_checkpoint(int i, float p[3])
{
    const Checkpoint *cp;

    if (i < 0 || i >= CP_COUNT) {
        p[0] = p[1] = p[2] = 0.0f;
        return;
    }
    cp = &checkpoints[i];
    p[0] = cp->pos_0[0];
    p[1] = cp->pos_0[1];
    p[2] = cp->pos_0[2];
}

void nat_bridge_wreck(int i, NatBridgeWreck *o)
{
    const Car *car;
    int slot;

    memset(o, 0, sizeof *o);
    if (i < 0 || i >= CAR_COUNT)
        return;
    car = &cars[i];
    o->crash = car->enabled;
    o->respawn = car->respawn;
    o->selected = car->selected;
    o->clock = car->clock;
    slot = car->slot_7C6;
    if (slot >= 0 && slot < GAME_CAR_COUNT) {
        o->wreck = game_car[slot].clear;
        o->respawn_event = game_car[slot].respawn_event;
    }
}

void road_tables_init(const u8 *road);   /* game/track/road_tables_init.c */

int nat_bridge_road_header(uint16_t counts[6])
{
    const u8 *h = (const u8 *)chase_cam_target;
    int i;

    if (h == NULL)
        return 0;
    for (i = 0; i < 6; i++)
        counts[i] = (uint16_t)((h[2 * i] << 8) | h[2 * i + 1]);
    return 1;
}

void nat_bridge_road_clear_caches(void)
{
    s32 i, w;

    for (i = 0; i < CAR_COUNT; i++) {
        Car *car = &cars[i];

        car->unk_3A0 = 0; car->unk_3A4 = 0; car->unk_3A8 = 0; car->unk_3AC = 0;
        for (w = 0; w < 4; w++)
            car->wheelPoly_5A0[w] = 0;
        car->unk_648 = NULL;
    }
}

int nat_bridge_road_swap(const uint8_t *road, size_t len)
{
    u8 *block;
    u16 n[6];
    size_t need;
    int i;

    if (len < 16)
        return -1;
    for (i = 0; i < 6; i++)
        n[i] = (u16)((road[2 * i] << 8) | road[2 * i + 1]);
    need = 16u + (size_t)n[0] * 132 + (size_t)n[1] * 20 + (size_t)n[2] * 24 + (size_t)n[3] * 8 + (size_t)n[4] * 32 + (size_t)n[5];
    if (len < need)
        return -1;
    block = (u8 *)calloc(1, len + 16);
    memcpy(block, road, len);
    road_tables_init(block);
    nat_bridge_road_clear_caches();
    return 0;
}

int nat_bridge_car_body(int slot)
{
    return slot >= 0 && slot < SLOT_COUNT ? slots[slot].model : 0;
}

int nat_bridge_track_id(void) { return cp_hdr.unk_0; }

uint32_t nat_bridge_game_state(void) { return gstate; }

uint32_t nat_bridge_race_panel(void) { return (uint32_t)walk_disable; }

int nat_bridge_road_points(void)
{
    return route_pts != NULL ? (int)map_net : 0;
}

int nat_bridge_road_point(int i, int *x, int *z)
{
    if (route_pts == NULL || i < 0 || i >= (int)(sizeof route_pts->pts / sizeof route_pts->pts[0]))
        return 0;
    *x = route_pts->pts[i].x;
    *z = route_pts->pts[i].z;
    return 1;
}

size_t nat_bridge_car_state_size(void) { return sizeof(Car) + sizeof(CarData); }

void nat_bridge_car_state_save(int i, void *dst)
{
    u8 *out = (u8 *)dst;

    memcpy(out, &cars[NAT_IDX(i, CAR_COUNT)], sizeof(Car));
    memcpy(out + sizeof(Car), &game_car[NAT_IDX(i, GAME_CAR_COUNT)], sizeof(CarData));
}

void nat_bridge_car_state_restore(int i, const void *src)
{
    const u8 *in = (const u8 *)src;

    memcpy(&cars[NAT_IDX(i, CAR_COUNT)], in, sizeof(Car));
    memcpy(&game_car[NAT_IDX(i, GAME_CAR_COUNT)], in + sizeof(Car), sizeof(CarData));
}

int nat_bridge_car_kind(int i) { return cars[NAT_IDX(i, CAR_COUNT)].kind; }

uint32_t nat_bridge_game_frames(void) { return unk_80142AFC; }

int nat_bridge_cheat_code(int k, int *n, uint32_t held[20], uint32_t pressed[20])
{
    const CheatCode *code;
    int i;

    if (k < 0 || k >= (int)(sizeof cheat_codes / sizeof cheat_codes[0]))
        return 0;
    code = &cheat_codes[k];
    *n = (int)(code->words[0] >> 24);                  /* the step count is the first byte of the record */
    for (i = 0; i < 20; i++) {
        held[i] = code->words[1 + i];                  /* +4 + 4 * i */
        pressed[i] = code->words[21 + i];              /* +0x54 + 4 * i */
    }
    return 1;
}

void nat_bridge_menu_row_enable(int row)
{
    if (row >= 0 && row < (int)(sizeof menu_row_enabled / sizeof menu_row_enabled[0]))
        menu_row_enabled[row] = 1;
}

int nat_bridge_menu_selected(void) { return (int)menu_sel; }

/* ---- "Unlock all" ---- */

void unl_recompute(void);   /* modes/unl_recompute.c */

int nat_bridge_unlock_switches_apply(void)
{
    int changed = cheat_allcars != 1 || cheat_alltracks != 1 || cheat_allparts != 1;

    if (changed) {
        cheat_allcars = 1;
        cheat_alltracks = 1;
        cheat_allparts = 1;
    }
    return changed;
}

/* a word address that lies in RDRAM with `len` bytes behind it */
static int unlock_ptr_ok(u32 a, u32 len)
{
    return (a & 0xFF800000u) == 0x80000000u && len <= 0x800000u - (a & 0x7FFFFFu);
}

/* every active player's slot -> object -> handle -> profile: the chain unl_recompute reads (a player with no profile handle ends the chain at the handle) */
int nat_bridge_unlock_players_ready(void)
{
    s32 n = num_humans;
    s32 p;

    if (n < 1 || n > 4)
        return 0;
    for (p = 0; p < n; p++) {
        u32 slot = players[p].handle_48 != NULL ? nat_map_n64(players[p].handle_48) : 0;
        u32 object, handle;

        if (!unlock_ptr_ok(slot, 4))
            return 0;
        object = nat_peek_u32(slot);
        if (!unlock_ptr_ok(object + 0x2Cu, 4))
            return 0;
        handle = nat_peek_u32(object + 0x2Cu);
        if (handle == 0)
            continue;
        if (!unlock_ptr_ok(handle, 4) || !unlock_ptr_ok(nat_peek_u32(handle), 0x810u))
            return 0;
    }
    return 1;
}

void nat_bridge_unlock_recompute(void)
{
    unl_recompute();
}

uint32_t nat_bridge_sched_task_address(const void *sched_task)
{
    return nat_map_n64(&((const OSScTask *)sched_task)->task_type);
}

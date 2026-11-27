/*
 * nat_bridge.c -- the race and car state the Mac bridge reports, read from (and a few writes into) the native records. See nat_bridge.h.
 */
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "native/nat_idx.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bridge.h"
#include "native/nat_gfx3d.h"
#include "native/nat_gbi.h"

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
    return players[0].car_slot;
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
    o->vel[0] = car->RWV_x;
    o->vel[1] = car->RWV_y;
    o->vel[2] = car->RWV_z;
    o->M[0] = car->UV_00;
    o->M[1] = car->UV_01;
    o->M[2] = car->UV_02;
    o->M[3] = car->UV_10;
    o->M[4] = car->UV_11;
    o->M[5] = car->UV_12;
    o->M[6] = car->UV_20;
    o->M[7] = car->UV_21;
    o->M[8] = car->UV_22;
    o->speed = sqrtf(o->vel[0] * o->vel[0] + o->vel[1] * o->vel[1] + o->vel[2] * o->vel[2]);
    o->rpm = car->rpm;
    o->gear = car->mainin_gear;
    o->steer = car->steer;
    o->gas = car->gas;
    o->brake = car->mainin_brake;
    o->lap = car->laps;
    o->next_cp = car->next_cp;
    o->kind = car->kind;
    slot = car->slot;
    if (slot >= 0 && slot < GAME_CAR_COUNT) {
        const CarData *record = &game_car[slot];

        o->place = record->place;
        o->finished = record->place_locked;
        o->finish_time = record->fintime;
        o->race_dist = record->distance;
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
    car->lastRWR_x = pos[0];
    car->lastRWR_y = pos[1];
    car->lastRWR_z = pos[2];
    car->RWV_x = 0.0f;
    car->RWV_y = 0.0f;
    car->RWV_z = 0.0f;
    car->V_x = 0.0f;
    car->V_y = 0.0f;
    car->V_z = 0.0f;
    car->W_x = 0.0f;
    car->W_y = 0.0f;
    car->W_z = 0.0f;
    car->UV_00 = M[0];
    car->UV_01 = M[1];
    car->UV_02 = M[2];
    car->UV_10 = M[3];
    car->UV_11 = M[4];
    car->UV_12 = M[5];
    car->UV_20 = M[6];
    car->UV_21 = M[7];
    car->UV_22 = M[8];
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
    p[0] = cp->pos[0];
    p[1] = cp->pos[1];
    p[2] = cp->pos[2];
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
    slot = car->slot;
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

        car->wheel_cell_0 = 0; car->wheel_cell_1 = 0; car->wheel_cell_2 = 0; car->wheel_cell_3 = 0;
        for (w = 0; w < 4; w++)
            car->wheelPoly[w] = 0;
        car->push_poly = NULL;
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

int nat_bridge_track_id(void) { return cp_hdr.start_time; }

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

uint32_t nat_bridge_game_frames(void) { return game_frames; }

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
        u32 slot = players[p].profile != NULL ? nat_map_n64(players[p].profile) : 0;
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

/* ---- the frame's output buffers as the RSP reads them ----
 * The frame blocks (frame_dl: the head with the viewports, the light-direction vertices, the matrices and look-at lights, then the command area) and
 * the vertex buffers (vtx_buffer) are native records the game writes typed, placed at the addresses the display list's words name (game_late_init).
 * The word at byte `off` of each, big-endian, from its members. */
static u32 vertex_word(const s16 ob[3], u16 flag, const s16 tc[2], const u8 color[4], u32 off)
{
    switch ((off & 15) / 4) {
    case 0: return (u32)(u16)ob[0] << 16 | (u16)ob[1];
    case 1: return (u32)(u16)ob[2] << 16 | flag;
    case 2: return (u32)(u16)tc[0] << 16 | (u16)tc[1];
    default: return (u32)color[0] << 24 | (u32)color[1] << 16 | (u32)color[2] << 8 | color[3];
    }
}

static u32 frame_block_word(const FrameDl *f, u32 off)
{
    const FrameHead *h = (const FrameHead *)f->head;
    const u8 *p = f->head + off;
    u32 w;

    if (off >= GFX3D_CMD_OFFSET) {
        const GfxCmd *c = &f->cmds[(off - GFX3D_CMD_OFFSET) / 8];

        return (off & 4) ? c->w1 : c->w0;
    }
    if (off < 64) {                                   /* the viewports: halfwords */
        const FrameVp *v = &h->vp[off / 16];
        const s16 *q = (off & 8) ? v->translate : v->scale;
        u32 k = (off & 7) / 2;

        return (u32)(u16)q[k] << 16 | (u16)q[k + 1];
    }
    if (off < 128) {                                  /* the light-direction vertices */
        const FrameVtx *v = &h->vtx[(off - 64) / 16];

        return vertex_word(v->ob, v->flag, v->tc, v->color, off);
    }
    if (off >= 640 && off < 1664)                     /* the look-at lights: bytes */
        return (u32)p[0] << 24 | (u32)p[1] << 16 | (u32)p[2] << 8 | p[3];
    memcpy(&w, p, 4);                                 /* the matrices (projection, look-at, identity, the scene walk's): words */
    return w;
}

/* the other typed output blocks (nat_bridge_out_add) */
#define OUT_BLOCKS 32
static struct {
    u32 phys, size, rec_off;
    const u8 *host;
    int kind;
} out_blocks[OUT_BLOCKS];

void nat_bridge_out_add(uint32_t n64, const void *host, uint32_t size, uint32_t rec_off, int kind)
{
    s32 i;

    for (i = 0; i < OUT_BLOCKS && out_blocks[i].host != NULL; i++)
        ;
    if (i == OUT_BLOCKS)
        pp_fault("nat_bridge_out_add: more typed output blocks than the table holds", n64);
    out_blocks[i].phys = n64 & 0x1FFFFFFFu;
    out_blocks[i].size = size;
    out_blocks[i].rec_off = rec_off;
    out_blocks[i].host = (const u8 *)host;
    out_blocks[i].kind = kind;
}

void nat_bridge_out_remove(const void *host)
{
    s32 i;

    for (i = 0; i < OUT_BLOCKS; i++)
        if (out_blocks[i].host == host)
            out_blocks[i].host = NULL;
}

/* the words of the typed output blocks in [phys, phys + n), big-endian */
static void out_block_bytes(uint32_t phys, uint8_t *dst, uint32_t n)
{
    s32 i;
    u32 a;

    for (i = 0; i < OUT_BLOCKS; i++) {
        u32 lo, hi;

        if (out_blocks[i].host == NULL)
            continue;
        lo = out_blocks[i].phys + out_blocks[i].rec_off;
        hi = out_blocks[i].phys + out_blocks[i].size;
        if (phys + n <= lo || phys >= hi)
            continue;
        for (a = phys; a < phys + n; a += 4) {
            uint8_t *d = dst + (a - phys);
            u32 off, w;

            if (a < lo || a + 4 > hi)
                continue;
            off = a - lo;
            if (out_blocks[i].kind == NAT_BRIDGE_OUT_VTX) {
                VtxRec v;

                if ((off & ~15u) + 16 > hi - lo)
                    continue;
                memcpy(&v, out_blocks[i].host + out_blocks[i].rec_off + (off & ~15u), sizeof v);
                w = vertex_word(v.ob, v.flag, v.tc, v.color, off);
            } else {
                memcpy(&w, out_blocks[i].host + out_blocks[i].rec_off + off, 4);
            }
            d[0] = (uint8_t)(w >> 24);
            d[1] = (uint8_t)(w >> 16);
            d[2] = (uint8_t)(w >> 8);
            d[3] = (uint8_t)w;
        }
    }
}

void nat_bridge_frame_bytes(uint32_t phys, uint8_t *dst, uint32_t n)
{
    s32 i;
    u32 a;

    out_block_bytes(phys, dst, n);

    for (i = 0; i < 2; i++) {
        u32 fb = taskrec[i].commands != NULL ? gfx_address_of(taskrec[i].commands) & 0x1FFFFFFFu : 0u;   /* the task's frame block, as the RSP addresses it */
        u32 fe = taskrec[i].commands != NULL ? fb + (u32)sizeof frame_dl[i] : fb;
        u32 vb = (GFX3D_VTX_BASE & 0x1FFFFFFFu) + GFX3D_VTX_BYTES * (u32)i;
        u32 ve = vb + GFX3D_VTX_BYTES;

        if ((phys + n <= fb || phys >= fe) && (phys + n <= vb || phys >= ve))
            continue;
        for (a = phys; a < phys + n; a += 4) {
            uint8_t *d = dst + (a - phys);
            u32 w;

            if (a >= fb && a < fe) {
                w = frame_block_word(&frame_dl[i], a - fb);
            } else if (a >= vb && a < ve) {
                const VtxRec *v = &vtx_buffer[i][(a - vb) / 16];

                w = vertex_word(v->ob, v->flag, v->tc, v->color, a - vb);
            } else {
                continue;
            }
            d[0] = (uint8_t)(w >> 24);
            d[1] = (uint8_t)(w >> 16);
            d[2] = (uint8_t)(w >> 8);
            d[3] = (uint8_t)w;
        }
    }
}

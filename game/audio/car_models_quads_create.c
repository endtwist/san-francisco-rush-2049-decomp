/*
 * car_models_quads_create — creates the per-car overlay primitives for the six car slots.
 *
 * For every active car (+1992 of the 2056-byte records at 0x8014A250) it calls
 * pp_car_model_build(i, 15, 1) and pp_car_scene_slots_init(i). Then, for each active
 * car, it fills the car's main 24-byte record (callback 0x8008D120, owner i,
 * scale from 0x801543CC) and allocates a primitive for it with prim_alloc
 * (alpha 192, group flags 1 or 15 depending on bit 256 of 0x801174B4), storing
 * the primitive's index in the record. With two or more humans and a slot
 * config byte of 6, it then takes a colour (from the table at 0x8011B558, by
 * slot or, when 0x8014A110 is 6, by the team table 0x8012E67C) and gives the car one
 * peer record per other slot j (callback 0x8008C884, target j) with its own
 * primitive; leftover peer records are cleared.
 *
 * ROM: 0x800B1B48 (992 bytes)
 * Native: the three 24-byte records of a car (+512 main, +536 and +560 peers) are slots 10 to 12 of the car's CarSlot table (callback cb, owner index, target
 * state, scale time, primitive handle); the corner table is `corner` (four QuadCorners: the positions prim_alloc takes), the main colour is the word at
 * 0x8011AD8C (the bytes unk_8011AD60.unk_2C_ / unk_2E_ and car_shadow_alpha, assembled into a local word) and the peer colour a local word of the table row.
 * prim_alloc takes the positions and the colour word as native pointers and returns the index of the polygon record (-1: all in use, where the
 * original's address difference of 0 gave the handle below). car_model_build is converted; car_scene_slots_init is still the ported function (under the harness
 * the registry call, in the end state the call itself).
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "native/nat_stage.h"
#include "native/ptr_placeholders.h"
#include "render/car_native.h"
#include "rom_calls.h"

#define SHADOW_COLOUR_ADDR 0x8011AD8Cu    /* the colour word of the main primitive (RGB constants, alpha car_shadow_alpha) */
#define POLY_POOL_BASE 0x8015B268u
#define FRAME_SIZE 8                     /* the original's PP_FRAME: the peer colour at offset 0 */

void pp_car_models_quads_create(void);
void pp_car_model_build(s16 index, s16 palette, s32 mode);
void pp_car_scene_slots_init(s16 slot);
s32 (prim_alloc)(s32 active, const Vec3 *vertices, u16 parameter, const u32 *color, u16 flags, s32 indexed);

/* the polygon record's index as the original stored it: the record's address less the pool's base over the record size (an index, or for a failed
 * allocation, whose "address" was 0, the quotient of the wrapped difference) */
static s16 record_handle(s32 index)
{
    if (index < 0)
        return (s16)((s32)(0u - POLY_POOL_BASE) / 88);
    return (s16)index;
}

/* allocates a primitive over the corner table; `record` is the polygon record's index */
static s32 primitive_make(u16 parameter, u32 colour_word, u32 colour_addr, u16 flags)
{
    s32 created = -1;
    u32 record_addr;

    (void)record_addr;
    NAT_CALL(record_addr = prim_alloc(4, nat_map_n64(corner), parameter, colour_addr, flags, 1),
             created = (prim_alloc)(4, (const Vec3 *)corner, parameter, &colour_word, flags, 1),
             created = record_addr != 0 ? (s32)((record_addr - POLY_POOL_BASE) / 88u) : -1);
    return created;
}

void pp_car_models_quads_create(void)
{
    s16 i;
    s32 j;
    s32 flags;
    s32 created;
    s32 peer;
    CarSlot *car_slots;
    CarSlot *main_slot;

    _Static_assert(sizeof(QuadCorner) == sizeof(Vec3), "the corner table is an array of Vec3");
    for (i = 0; i < 6; i++) {
        if (NAT_AT(cars, i).in_game_7C8) {
            NAT_CALL(car_model_build(i, 15, 1), pp_car_model_build(i, 15, 1));
            NAT_CALL(car_scene_slots_init(i), pp_car_scene_slots_init(i));
        }
    }
    for (i = 0; i < 6; i++) {
        u32 colour_word;

        if (!NAT_AT(cars, i).in_game_7C8)
            continue;
        car_slots = car_slot_table(i);
        main_slot = &car_slots[10];
        main_slot->cb = 0x8008D120u;
        main_slot->index = i;
        main_slot->time = race_clock;
        car_shadow_alpha = 192;
        if (gstate & 256)
            flags = 1;
        else
            flags = 15;
        colour_word = ((u32)unk_8011AD60.unk_2C_ << 16) | ((u32)unk_8011AD60.unk_2E_ << 8) | car_shadow_alpha;
        created = primitive_make(arr_80161368[6], colour_word, SHADOW_COLOUR_ADDR, (u16)(flags | 33280));
        main_slot->handle = record_handle(created);
        if (num_humans < 2 || NAT_AT(slots, i).kind_7 != 6)
            continue;
        {
            const arr_8011B558_t *row = &NAT_AT(arr_8011B558, game_mode == 6 ? (s32)NAT_AT(team_table, i) : (s32)i);
            u8 colour_bytes[4];

            colour_bytes[0] = row->r;
            colour_bytes[1] = row->g;
            colour_bytes[2] = row->unk_2;
            colour_bytes[3] = row->unk_3;
            colour_word = ((u32)colour_bytes[0] << 24) | ((u32)colour_bytes[1] << 16) | ((u32)colour_bytes[2] << 8) | colour_bytes[3];
            if (NAT_HARNESS())
                nat_stage_bytes(NAT_FRAME_ADDR(FRAME_SIZE, 0), colour_bytes, 4);
        }
        peer = 0;
        for (j = 0; j < nplayers; j++) {
            CarSlot *slot;

            if (i == j)
                continue;
            slot = &car_slots[11 + peer];
            slot->cb = 0x8008C884u;
            slot->index = i;
            slot->state = (s16)j;
            if (game_mode == 6)
                created = primitive_make(arr_80161368[7], colour_word, NAT_FRAME_ADDR(FRAME_SIZE, 0), (u16)((1 << j) | 12800));
            else
                created = primitive_make(arr_80161368[7], colour_word, NAT_FRAME_ADDR(FRAME_SIZE, 0), (u16)((1 << j) | 4608));
            NAT_AT(poly_records, created).z = 1;
            slot->handle = record_handle(created);
            peer++;
        }
        while (peer < 2) {
            car_slots[11 + peer].cb = 0;
            car_slots[11 + peer].handle = -1;
            peer++;
        }
    }
}

PPRet pp_thunk_car_models_quads_create(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_car_models_quads_create();
    return r;
}
const PPPortInfo pp_info_car_models_quads_create = { "car_models_quads_create", 0x800B1B48u, "", 'v', 32, pp_thunk_car_models_quads_create, 'g' };

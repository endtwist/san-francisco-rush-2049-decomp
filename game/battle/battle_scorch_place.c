/*
 * battle_scorch_place — leaves a scorch mark under an exploding car (battle overlay, image B).
 *
 * pos is the car's position, car its index. Nothing is done while any of the car's four wheel-gap floats exceeds 8.0. The four corners of a
 * 12 by 12 square around pos (3 above it) are each probed against the track (trk_surface_probe): on a hit the corner moves to the hit point
 * (0.25 above it). Adjacent corners must differ by at most 3.0 in height and 200 in squared distance, else no mark. The marks are a ring of 25
 * poly records (scorch_ring): once the ring is full the next record is recycled (record_set_flag_8000), otherwise a new one is made
 * (prim_alloc); the four records after it get the fade table entries 1 to 4 and the new mark the corner quad (poly_record_set).
 *
 * Native: the corners and the surface hit are locals. The mark's primitive and the fade table are the overlay's data (scorch_vertices, scorch_fade); prim_alloc and
 * poly_record_set are called directly (a record is its index in poly_records; under the harness NAT_CALL replays the recorded registry call with the N64 operands).
 * trk_surface_probe takes the grid, polygon table and lists its thunk gathers: it stays a registry call that takes the corner words and writes the hit through the cells
 * of the original's 0xF8-byte frame (nat_stage.h: the corners are staged into the cells the callee reads, the hit is read from the cells it wrote).
 *
 * ROM: 0x8038A408 (1220 bytes)
 */
#include <math.h>
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "native/nat_stage.h"
#include "native/ptr_placeholders.h"
#include "rom_calls.h"

#undef prim_alloc          /* rom_calls.h names the registry calls; the native functions are called below */
#undef poly_record_set

void battle_scorch_place(const f32 *pos, s32 car);
struct FlagRecord;
extern void pp_record_set_flag_8000(struct FlagRecord *rec);   /* render/record_set_flag_8000.c: sets bit 15 of the record's flag halfword (the head of a PolyRecord) */

#define FRAME 0xF8u
extern s32 prim_alloc(s32 active, const Vec3 *vertices, u16 parameter, const u32 *color, u16 flags, s32 indexed);   /* render/prim_alloc.c */
extern void poly_record_set(s32 record, s32 count, const Vec3 *positions, u16 parameter, const u32 *color, u16 flags, s32 indexed);   /* render/poly_record_set.c */

/* the registry calls of these two functions, for the replay under the harness (their macros are undefined above) */
static u32 replay_prim_alloc(u32 active, u32 vertices, u32 parameter, u32 color, u32 flags, u32 indexed)
{
    return pp_call_i(0x800A78BCu, "iiiiii", "prim_alloc", 6, pp_ai(active), pp_ai(vertices), pp_ai(parameter), pp_ai(color), pp_ai(flags), pp_ai(indexed));
}

static void replay_poly_record_set(u32 record, u32 count, u32 positions, u32 parameter, u32 color, u32 flags, u32 indexed)
{
    pp_call_v(0x8008C074u, "iiiiiii", "poly_record_set", 7, pp_ai(record), pp_ai(count), pp_ai(positions), pp_ai(parameter), pp_ai(color), pp_ai(flags), pp_ai(indexed));
}

static PolyRecord *record_at(u32 n64)
{
    return n64 != 0 ? (PolyRecord *)nat_ptr(n64) : NULL;
}

/* a record by the index prim_alloc gives (-1: none) and the index of a record */
static PolyRecord *record_pointer(s32 index)
{
    return index >= 0 ? &NAT_AT(poly_records, index) : NULL;
}

static s32 record_index(const PolyRecord *rec)
{
    if (rec == NULL)
        pp_fault("scorch mark without a polygon record", 0);
    return (s32)(rec - poly_records);
}

static u32 record_n64(const PolyRecord *rec)
{
    return rec != NULL ? nat_map_n64(rec) : 0;
}

void battle_scorch_place(const f32 *pos, s32 car)
{
    static const u8 pairs[4][2] = { { 0, 1 }, { 1, 2 }, { 2, 3 }, { 3, 0 } };
    const Car *c = &NAT_AT(cars, car);
    ScorchRing *ring = &scorch_ring;
    f32 corner[4][3];
    f32 hit[3];
    s32 i;
    s32 idx;
    s32 next;
    PolyRecord *mark;

    if (8.0f < c->wheel_gap[0])
        return;
    if (8.0f < c->wheel_gap[1])
        return;
    if (8.0f < c->wheel_gap[2])
        return;
    if (8.0f < c->wheel_gap[3])
        return;
    for (i = 0; i != 4; i++) {
        corner[i][0] = pos[0];
        corner[i][1] = pos[1];
        corner[i][2] = pos[2];
        corner[i][1] = corner[i][1] + 3.0f;
        switch (i) {
        case 0:
            corner[i][0] = corner[i][0] + -6.0f;
            corner[i][2] = corner[i][2] + 6.0f;
            break;
        case 1:
            corner[i][0] = corner[i][0] + -6.0f;
            corner[i][2] = corner[i][2] + -6.0f;
            break;
        case 2:
            corner[i][0] = corner[i][0] + 6.0f;
            corner[i][2] = corner[i][2] + -6.0f;
            break;
        default:
            corner[i][0] = corner[i][0] + 6.0f;
            corner[i][2] = corner[i][2] + 6.0f;
            break;
        }
        NAT_STAGE_F32V(NAT_FRAME_ADDR(FRAME, 0x98 + 12 * i), corner[i], 3);
        if (trk_surface_probe(NAT_FRAME_ADDR(FRAME, 0x98 + 12 * i), NAT_FRAME_ADDR(FRAME, 0xEC), NAT_FRAME_ADDR(FRAME, 0xC8)) != 0) {
            nat_local_f32v(NAT_FRAME_ADDR(FRAME, 0xEC), hit, 3);
            corner[i][0] = hit[0];
            corner[i][2] = hit[2];
            corner[i][1] = hit[1] + 0.25f;
        }
    }
    for (i = 0; i < 4; i++) {
        const f32 *a = corner[pairs[i][0]];
        const f32 *b = corner[pairs[i][1]];
        f32 dy = a[1] - b[1];
        f32 dx = a[0] - b[0];
        f32 dz = a[2] - b[2];

        if (3.0f < fabsf(dy))
            return;
        if (200.0f < dz * dz + (dx * dx + dy * dy))
            return;
    }
    if (ring->full != 0) {
        idx = ring->next;
        NAT_CALL(pp_call_v(0x8008C874u, "i", "record_set_flag_8000", 1, pp_ai(record_n64(NAT_AT(ring->mark, idx)))), pp_record_set_flag_8000((struct FlagRecord *)NAT_AT(ring->mark, idx)));
        next = idx + 1;
        ring->next = (u16)next;
        if (!((u16)next < 25))
            ring->next = 0;
    } else {
        idx = ring->next;
        NAT_CALL(mark = record_at(replay_prim_alloc(4, nat_map_n64(scorch_vertices), ring->sprite, nat_map_n64(scorch_fade), 0x820F, 1)),
                 mark = record_pointer(prim_alloc(4, (const Vec3 *)scorch_vertices, ring->sprite, scorch_fade, 0x820F, 1)));
        NAT_AT(ring->mark, idx) = mark;
        next = ring->next + 1;
        ring->next = (u16)next;
        if (!((u16)next < 25)) {
            ring->next = 0;
            ring->full = 1;
        }
    }
    next = idx + 1;
    for (i = 1; i != 5; i++, next++) {
        PolyRecord *fade = NAT_AT(ring->mark, next < 25 ? next : next - 25);

        if (fade != NULL)
            NAT_CALL(replay_poly_record_set(record_n64(fade), 0, 0, 0, nat_map_n64(&scorch_fade[i]), 0, 0),
                     poly_record_set(record_index(fade), 0, NULL, 0, &scorch_fade[i], 0, 0));
    }
    NAT_STAGE_F32V(NAT_FRAME_ADDR(FRAME, 0x98), &corner[0][0], 12);
    NAT_CALL(replay_poly_record_set(record_n64(NAT_AT(ring->mark, idx)), 0, NAT_FRAME_ADDR(FRAME, 0x98), 0, nat_map_n64(scorch_fade), 0x60F, 0),
             poly_record_set(record_index(NAT_AT(ring->mark, idx)), 0, (const Vec3 *)corner, 0, scorch_fade, 0x60F, 0));
}

PPRet pp_thunk_battle_scorch_place(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    battle_scorch_place((const f32 *)nat_ptr(a[0].v.i), (s32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_battle_scorch_place = { "battle_scorch_place", 0x8038A408u, "ii", 'v', 32, pp_thunk_battle_scorch_place, 'h' };

/*
 * phys_wheel_force — finds the road under one wheel and fills its contact state.
 *
 * Called four times by phase A. Takes the car, the wheel's world position, an output
 * point, an output road code, an output basis and the wheel number. The position's x
 * and z (floored the way the ROM does) select a cell of the collision grid
 * (per-wheel cache in the car), which gives a list of face indices. Each face whose
 * type (flags & 15) is not 5, 6 or 15 is tested with trk_poly_test; the nearest hit
 * deeper than -5 (250 as the start depth) provides the road point, basis and the
 * face hint (wheelPoly) of the wheel. Wall faces (0x2000) and path faces (0x1000) are refined
 * with trk_road_tube and fPathInterp. The face fills the road code (type), the
 * visual code (sviscode), the slope (roadboost, negated by flag 0x8000) and the surface
 * attribute (sound_flags). Faces of type 3, 4 and 7 under 0.25 are triggers handled as
 * in face_contact (water, respawn, respawn with sound). With no face, the code and
 * attributes are 0, the point is the wheel position 200 units down and the basis
 * is the identity.
 *
 * ROM: 0x800C6AA0 (1564 bytes)
 * Native: takes the car, the position (three floats of the car), the point and the basis as float arrays, the road code as a word of the car and the
 * wheel number; the wheel's cell, face hint and attributes are the wheel-th element of the car's runs of consecutive words (checked below).
 * The faces are CollPoly records. The collision data callees (coll_quad_find, trk_polylist_decode, trk_poly_test, trk_road_tube, fPathInterp)
 * take untyped road data and stay registry calls: what they hand back lives in the words of the original's 0x148-byte frame (the cell slot at +0x116,
 * the face list from +0xB4, the hit point at +0xFC, the depth at +0x10C, the vertex index at +0x11A, the face basis at +0x124) and is read from there;
 * the road point is staged through the frame word run at +0xFC for the two refining calls. mat3_copy, car_respawn_start and snd_play are native, called
 * directly. The battle splash event (0x803914B4) is not native.
 *
 * dc-direct: 0x8008D6B0=math/mat3_copy.c, 0x800C54F0=cars/car_respawn_start.c, 0x80092360=audio/snd_play.c
 */
#include <stddef.h>
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_args.h"
#include "native/nat_bounds.h"
#include "native/nat_idx.h"
#include "native/nat_stage.h"
#include "physics/contact_native.h"
#include "rom_calls.h"
#undef mat3_copy              /* the converted functions, called directly */
#undef car_respawn_start
#undef snd_play

_Static_assert(offsetof(Car, unk_3AC) - offsetof(Car, unk_3A0) == 3 * sizeof(u32), "the four grid cells of the car are not consecutive");
_Static_assert(offsetof(Car, sviscode_3) == offsetof(Car, sviscode) + 3 * sizeof(u16), "sviscode");
_Static_assert(offsetof(Car, roadboost_3) - offsetof(Car, roadboost) == 3 * sizeof(s16), "roadboost");
_Static_assert(offsetof(Car, sound_flags_3) - offsetof(Car, sound_flags_0) == 3 * sizeof(s16), "sound_flags");
_Static_assert(offsetof(Car, wheelPoly_5A0) + 4 * sizeof(u16) <= offsetof(Car, magicdif), "wheelPoly");

void mat3_copy(const f32 *src, f32 *dst);
void car_respawn_start(s16 slot, s32 arg1);
u32 pp_snd_play(u32 index, u32 other, u32 value, u8 mode);
void phys_wheel_force(Car *car, const f32 *pos, f32 *out, s32 *code, f32 *basis, s32 wheel);

#define FRAME_SIZE 0x148
#define FRAME_LIST 0xB4             /* the decoded face indices (u16), up to 36 */
#define FRAME_LIST_ENTRIES 36
#define FRAME_POINT 0xFC            /* the road point trk_poly_test writes */
#define FRAME_DEPTH 0x10C
#define FRAME_CELL_SLOT 0x116       /* the slot (s16) coll_quad_find reports */
#define FRAME_VERTEX 0x11A          /* the vertex index (u16) of the face edge */
#define FRAME_BASIS 0x124           /* the face basis trk_poly_test writes */
#define FRAME(off) NAT_FRAME_ADDR(FRAME_SIZE, (off))

#define WHEELS 4
#define START_DEPTH 250.0f
#define DEPTH_LIMIT -5.0f
#define FACE_SOLID_WALL 0x2000
#define FACE_PATH 0x1000
#define FACE_SLOPE_NEGATIVE 0x8000
#define TRIGGER_DEPTH 0.25f
#define SOUND_RESPAWN 0x15

/* the 3x3 identity (the basis of a wheel over no road) */
static const f32 identity[9] = { 1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f };

/* the s16 / u16 a registry callee left in the frame at `addr` (the even halfword is the high half of its word) */
static s32 frame_s16(u32 addr)
{
    return (s16)(nat_ld_u32(addr & ~3u) >> ((addr & 2u) ? 0 : 16));
}
static u32 frame_u16(u32 addr)
{
    return (u16)(nat_ld_u32(addr & ~3u) >> ((addr & 2u) ? 0 : 16));
}

/* the wheel found no road: zero code and attributes, the point 200 units below the position, the identity basis */
static void no_road(const f32 *pos, f32 *out, s32 *code, f32 *basis, u16 *visual, s16 *boost, s16 *attributes, s32 wheel)
{
    *code = 0;
    visual[wheel] = 0;
    boost[wheel] = 0;
    attributes[wheel] = 0;
    out[0] = pos[0];
    out[1] = pos[1] - -200.0f;
    out[2] = pos[2];
    mat3_copy(identity, basis);
}

/* phys_wheel_force @ 0x800C6AA0 */
void phys_wheel_force(Car *car, const f32 *pos, f32 *out, s32 *code, f32 *basis, s32 wheel)
{
    u16 list[FRAME_LIST_ENTRIES];     /* the face indices of the cell */
    f32 point[3];                     /* the hit point of the face under test */
    f32 candidate[9];                 /* its basis */
    f32 depth;
    s32 slot;
    s32 vertex = 0;                   /* the edge of the best face */
    const u32 w = nat_idx(wheel, WHEELS);
    u32 *const cell_of = &car->unk_3A0;
    u16 *const hint = &car->wheelPoly_5A0[0];
    u16 *const visual = &car->sviscode[0];
    s16 *const boost = &car->roadboost;
    s16 *const attributes = &car->sound_flags_0;
    CollPoly *best = NULL;
    f32 deepest = START_DEPTH;
    u32 cell;
    u32 t;
    u32 src;
    u32 n;
    u32 i;
    f32 x = coll_floor(pos[0]);
    f32 z = coll_floor(pos[2]);

    cell = coll_quad_find(cell_of[w], (s32)(s16)pp_f2i_s32(x), (s32)(s16)pp_f2i_s32(z), FRAME(FRAME_CELL_SLOT));
    if (cell == 0) {
        no_road(pos, out, code, basis, visual, boost, attributes, (s32)w);
        return;
    }
    cell_of[w] = cell;
    slot = frame_s16(FRAME(FRAME_CELL_SLOT));
    t = coll_u16(cell + 12 + 2 * (u32)slot);
    if (coll_u8(cell + 3) & (16u << (slot & 31)))
        t |= 0x10000u;
    if (t == 0) {
        no_road(pos, out, code, basis, visual, boost, attributes, (s32)w);
        return;
    }
    src = g_polylists + t;
    n = coll_u8(src);
    trk_polylist_decode(src + 1, n, FRAME(FRAME_LIST), hint[w]);
    for (i = 0; i < n; i++) {
        CollPoly *face;
        u32 kind;
        s32 hit;

        list[nat_idx((s32)i, FRAME_LIST_ENTRIES)] = (u16)frame_u16(FRAME(FRAME_LIST) + 2u * i);
        face = coll_face(list[i]);
        kind = face->type & 15;
        if (kind == 5 || kind == 6 || kind == 15)
            continue;
        nat_st_f32(FRAME(FRAME_DEPTH), deepest);
        hit = (s16)trk_poly_test(nat_map_n64(face), nat_map_n64(pos), 0, FRAME(FRAME_POINT), FRAME(FRAME_DEPTH), FRAME(FRAME_VERTEX), FRAME(FRAME_BASIS),
                                 DEPTH_LIMIT);
        if (hit == 0)
            continue;
        depth = nat_local_f32(FRAME(FRAME_DEPTH));
        if (DEPTH_LIMIT < depth && depth < deepest) {
            best = face;
            vertex = (s16)frame_u16(FRAME(FRAME_VERTEX));
            nat_local_f32v(FRAME(FRAME_POINT), point, 3);
            out[0] = point[0];
            deepest = depth;
            out[1] = point[1];
            out[2] = point[2];
            nat_local_f32v(FRAME(FRAME_BASIS), candidate, 9);
            mat3_copy(candidate, basis);
            hint[w] = list[i];
        }
    }
    if (deepest == START_DEPTH) {
        no_road(pos, out, code, basis, visual, boost, attributes, (s32)w);
        return;
    }
    if (out[1] < 1.0f && (best->cnt & 0x30))
        car->unk_648 = nat_map_n64(best);
    if (best->type & FACE_SOLID_WALL) {
        nat_stage_f32v(FRAME(FRAME_POINT), out, 3);
        trk_road_tube(nat_map_n64(best), (u32)(u16)vertex, nat_map_n64(pos), FRAME(FRAME_POINT), nat_map_n64(basis), START_DEPTH);
        nat_local_f32v(FRAME(FRAME_POINT), out, 3);
        if (out[1] < DEPTH_LIMIT) {
            no_road(pos, out, code, basis, visual, boost, attributes, (s32)w);
            return;
        }
    } else if (best->type & FACE_PATH) {
        nat_stage_f32v(FRAME(FRAME_POINT), out, 3);
        fPathInterp(nat_map_n64(best), (u32)(u16)vertex, nat_map_n64(pos), FRAME(FRAME_POINT), nat_map_n64(basis));
        nat_local_f32v(FRAME(FRAME_POINT), out, 3);
    }
    *code = best->type & 15;
    visual[w] = (u16)((best->type & 0xF0) >> 4);
    boost[w] = (s16)((best->type & 0xF00) >> 8);
    if (best->type & FACE_SLOPE_NEGATIVE)
        boost[w] = (s16)-boost[w];
    attributes[w] = (s16)best->cnt;
    if (best->cnt & 0x30)
        attributes[w] = (s16)(best->cnt & 0x7FF);
    {
        s32 kind = *code;

        if ((kind == 3 || kind == 4 || kind == 7) && out[1] < TRIGGER_DEPTH) {
            s32 player = car->slot_7C6;
            const CarData *record = &NAT_AT(game_car, player);

            if (record->pl_excluded != 0 || record->clear != 0 || car->respawn != -1)
                return;
            if (kind == 4) {
                s32 mode = game_mode;

                if (mode == 6 || mode == 4)
                    pp_call_v(0x803914B4u, "iii", "battle_splash", 3, pp_ai((u32)(s32)(s8)player), pp_ai((u32)(s32)(s8)player), pp_ai((u32)-1));
                car->enabled = 1;
            } else if (kind == 7) {
                car->index = 1;
                car_respawn_start((s16)player, 1);
            } else {
                car->index = 1;
                car_respawn_start((s16)player, 1);
                if (sfx_enable.unk_0 != 0)
                    pp_snd_play(SOUND_RESPAWN, 0, 1, 2);
            }
        }
    }
}

PPRet pp_thunk_phys_wheel_force(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    f32 out[3];

    /* the point is three words of the caller's frame (or of a record); the position, the road code and the basis are words of the car */
    nat_ld_f32v(a[2].v.i, out, 3);
    phys_wheel_force((Car *)nat_ptr(a[0].v.i), (const f32 *)nat_ptr(a[1].v.i), out, (s32 *)nat_ptr(a[3].v.i), (f32 *)nat_ptr(a[4].v.i), (s32)a[5].v.i);
    nat_st_f32v(a[2].v.i, out, 3);
    return r;
}
const PPPortInfo pp_info_phys_wheel_force = { "phys_wheel_force", 0x800C6AA0u, "iiiiii", 'v', 32, pp_thunk_phys_wheel_force, 'h' };

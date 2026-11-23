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
 * The faces are CollPoly records. The collision data callees are the typed queries of coll_native.c (the cell search, the polygon list decode, the polygon
 * test, the tube and path refinements), called with locals: the face list, the hit point, the depth, the vertex index and the face basis are
 * locals of the function. mat3_copy, car_respawn_start and snd_play are native, called directly; the battle hit event battle_hit_event is the
 * battle overlay function, called directly.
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
#include "physics/contact_native.h"

_Static_assert(offsetof(Car, wheel_cell_3) - offsetof(Car, wheel_cell_0) == 3 * sizeof(u32), "the four grid cells of the car are not consecutive");
_Static_assert(offsetof(Car, sviscode_3) == offsetof(Car, sviscode) + 3 * sizeof(u16), "sviscode");
_Static_assert(offsetof(Car, roadboost_3) - offsetof(Car, roadboost) == 3 * sizeof(s16), "roadboost");
_Static_assert(offsetof(Car, sound_flags_3) - offsetof(Car, sound_flags_0) == 3 * sizeof(s16), "sound_flags");
_Static_assert(offsetof(Car, wheelPoly) + 4 * sizeof(u16) <= offsetof(Car, magicdif), "wheelPoly");

void mat3_copy(const f32 *src, f32 *dst);
void car_respawn_start(s16 slot, s32 arg1);
u32 pp_snd_play(u32 index, u32 other, u32 value, u8 mode);
void phys_wheel_force(Car *car, const f32 *pos, f32 *out, s32 *code, f32 *basis, s32 wheel);
void battle_hit_event(s32 a, s32 b, s32 c);   /* battle/src/battle_rules.c: the battle hit event (ROM 0x803914B4) */

#define FRAME_LIST_ENTRIES 36       /* the face indices of one cell the original had room for */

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
    s16 slot = 0;                     /* the slot of the cell that holds the wheel */
    s16 edge;                         /* the edge of the face under test */
    s32 vertex = 0;                   /* the edge of the best face */
    f32 tube[3];
    const u32 w = nat_idx(wheel, WHEELS);
    u32 *const cell_of = &car->wheel_cell_0;
    u16 *const hint = &car->wheelPoly[0];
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

    cell = coll_cell_find(cell_of[w], (s16)pp_f2i_s32(x), (s16)pp_f2i_s32(z), &slot);
    if (cell == 0) {
        no_road(pos, out, code, basis, visual, boost, attributes, (s32)w);
        return;
    }
    cell_of[w] = cell;
    t = coll_u16(cell + 12 + 2 * (u32)slot);
    if (coll_u8(cell + 3) & (16u << (slot & 31)))
        t |= 0x10000u;
    if (t == 0) {
        no_road(pos, out, code, basis, visual, boost, attributes, (s32)w);
        return;
    }
    src = g_polylists + t;
    n = coll_u8(src);
    if (n > FRAME_LIST_ENTRIES)
        pp_fault("phys_wheel_force: a cell's face list is longer than the frame's list", n);
    coll_list_decode(src + 1, (s32)n, list, hint[w]);
    for (i = 0; i < n; i++) {
        CollPoly *face;
        u32 kind;
        s32 hit;

        face = coll_face(list[i]);
        kind = face->type & 15;
        if (kind == 5 || kind == 6 || kind == 15)
            continue;
        depth = deepest;
        hit = coll_poly_test(face, pos, NULL, point, &depth, &edge, candidate, DEPTH_LIMIT);
        if (hit == 0)
            continue;
        if (DEPTH_LIMIT < depth && depth < deepest) {
            best = face;
            vertex = edge;
            out[0] = point[0];
            deepest = depth;
            out[1] = point[1];
            out[2] = point[2];
            mat3_copy(candidate, basis);
            hint[w] = list[i];
        }
    }
    if (deepest == START_DEPTH) {
        no_road(pos, out, code, basis, visual, boost, attributes, (s32)w);
        return;
    }
    if (out[1] < 1.0f && (best->cnt & 0x30))
        car->push_poly = best;
    if (best->type & FACE_SOLID_WALL) {
        tube[0] = out[0];
        tube[1] = out[1];
        tube[2] = out[2];
        coll_road_tube((u16)vertex, pos, tube, basis, START_DEPTH);
        out[0] = tube[0];
        out[1] = tube[1];
        out[2] = tube[2];
        if (out[1] < DEPTH_LIMIT) {
            no_road(pos, out, code, basis, visual, boost, attributes, (s32)w);
            return;
        }
    } else if (best->type & FACE_PATH) {
        tube[0] = out[0];
        tube[1] = out[1];
        tube[2] = out[2];
        coll_path_interp((u16)vertex, pos, tube, basis);
        out[0] = tube[0];
        out[1] = tube[1];
        out[2] = tube[2];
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
            s32 player = car->slot;
            const CarData *record = &NAT_AT(game_car, player);

            if (record->pl_excluded != 0 || record->clear != 0 || car->respawn != -1)
                return;
            if (kind == 4) {
                s32 mode = game_mode;

                if (mode == 6 || mode == 4)
                    battle_hit_event((s32)(s8)player, (s32)(s8)player, -1);
                car->enabled = 1;
            } else if (kind == 7) {
                car->index = 1;
                car_respawn_start((s16)player, 1);
            } else {
                car->index = 1;
                car_respawn_start((s16)player, 1);
                if (sfx_enable.enabled != 0)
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

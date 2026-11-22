/*
 * fe10_tracksetup — set-up of the SELECT TRACK screen.
 *
 * fe_track_setup builds the screen: it checks which venues and tracks are offered (fe_track_venue_ok, fe_track_row_ok), creates the screen objects (fe_track_screen_objects) and the venue models (fe_track_venue_models)
 * and sets the screen words, cursors and sounds from the race options and the player count.
 *
 * ROM: 0x8038DFEC (1520 bytes)  fe_track_setup
 * ROM: 0x8038B834 (252 bytes)  fe_track_venue_ok
 * ROM: 0x8038ACB0 (416 bytes)  fe_track_row_ok
 * ROM: 0x8038CD14 (4824 bytes)  fe_track_venue_models
 * ROM: 0x8038C93C (936 bytes)  fe_track_screen_objects
 *
 * Native: the rows and venue records are fe_ovl_track_rows and fe_ovl_track_venues (record 19 of the venues is the heading), the carousel fe_ovl_track_carousel, the screen's words the track_* globals of the
 * spec; the scene-node, matrix, resource and model callees are called directly (under the harness NAT_CALL replays the registry call of the original with the N64 operands, locals at the address their slot had
 * in its frame). A venue model's display list and vertex block are host buffers (block_new) registered at the N64 address the game heap handed out; the model level (the loader's NlModel level 0) is
 * saved to track_saved_levels and replaced by track_venue_dl[venue] (tex, flags and distance cleared, the new display list and vertex block). The outline of a track is a ribbon of one quad per path
 * segment (build_ribbon): the corner arithmetic keeps the float operations and their order of the original. The names of the overlay's tuning values (track_setup_values) are proposals.
 * Left as registry calls: res_request (no native function), gate_road_cross_find, init_state_begin and profile_track_get (their native forms take profile and path views the thunks build from the state).
 * The set-up frame's word at +4 (a residue the draw code read as an uninitialised stack slot) is not written: the draw code's end state takes it as 0, which is what the original left there.
 */
#include "runtime/pp_rt.h"
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "native/nat_stage.h"
#include "native/loaders/nl_objs.h"
#include "rom_calls.h"

s32 fe_track_venue_ok(s32 venue);
s32 fe_track_row_ok(s32 k);
void fe_track_screen_objects(void);
void fe_track_venue_models(void);
void fe_track_setup(void);

extern s32 pp_unl_any_track(s32 idx);                                         /* unlocks/unl_any_track.c */
extern u32 pp_res_slot_data_get(s32 index);                                   /* memory/res_slot_data_get.c */
extern void (res_slot_release)(s32 i);                                        /* race/res_slot_release.c */
extern void pp_gate_table_load(void);                                         /* audio/gate_table_load.c */
extern void pp_road_data_load(void);                                          /* audio/road_data_load.c */
extern s32 pp_res_record_find_by_name(const u8 *name, s8 first, s8 last, s8 complain);   /* frontend/res_record_find_by_name.c */
extern s32 pp_sign_extend_call(u32 value, u32 data, s32 index, u32 flags);    /* math/sign_extend_call.c */
extern void *pp_MBOX_FindTexture_Err(const char *name, s16 *out, s8 lo, s8 hi, s32 err);   /* hud/MBOX_FindTexture_Err.c */
extern void pp_scene_node_tex_set(s16 node_index, s32 value, s32 word);       /* render/scene_node_tex_set.c */
extern void (scene_node_color_set)(s16 index, const u32 *color);              /* render/scene_node_color_set.c */
extern void (mat3_scale)(const f32 (*src)[3], f32 (*dst)[3], f32 scale);      /* math/mat3_scale.c */
extern void (mat3_tilt_x)(f32 angle, f32 (*uv)[3]);                           /* math/mat3_tilt_x.c */
extern void (mat3_turn_z)(f32 angle, f32 (*uv)[3]);                           /* math/mat3_turn_z.c */
extern void pp_view_records_reset_all(void);                                  /* objects/view_records_reset_all.c */
extern void pp_view_records_update(void);                                     /* objects/view_records_update.c */
extern void pp_view_record_reset(s16 arg0);                                   /* objects/view_record_reset.c */
extern void (controller_and_player_input_clear)(void);                        /* objects/controller_and_player_input_clear.c */
extern void pp_view_frame_quads_create(void);                                 /* objects/view_frame_quads_create.c */
extern Blit *pp_NewMultiBlit(s16 ulx, s16 uly, const void *table, s16 nblits);   /* hud/NewMultiBlit.c (table: BlitDescriptor records) */
extern u32 pp_heap_alloc(Heap *heap, u32 size);                               /* memory/heap_alloc.c */
extern s32 pp_profile_option_get(ProfileRef *owner, u8 selector);             /* save/profile_option_get.c */
extern void pp_profile_track_set(ProfileRef *handle, s32 selector, u8 value); /* save/profile_track_set.c */
extern void fe_track_light(s32 snap);                                         /* frontend/fe10_trackframe.c */

#define VENUE_COUNT 19            /* venues 0..18; the heading is venue record 19 */
#define VENUE_HEADING 19
#define TRACK_COUNT 6             /* venues 0..5 are tracks, with a path and a model of their own */
#define ROW_COUNT 21              /* the rows of the list */
#define SCREEN_RECORDS 48         /* fe_ovl_track_rows */
#define STATE_HEADING 6           /* the heading's model level and buffers are record 6 of track_venue_dl */
#define OPTION_FIRST 0x15         /* the options the profile keeps per track: option bytes 0x15 .. 0x28 */
#define OPTION_COUNT 20
#define TRACK_RESOURCE_BASE 0x9E  /* the resource of track v is 0x9E + v */
#define BLIT_DESCRIPTORS 0x11
#define ATTRACT_MODE (unk_80156994)   /* the attract demo is running (named by its use here) */
#define SPIN_STEP (unk_80142726)      /* the list's spin step setting: 0 = one unit a frame, else five times it */
#define MAP_MAX_Z (hud_801407B8.map_max_z)
#define MAP_MIN_Z (unk_801407D8)

_Static_assert(offsetof(options_t, unk_28) - offsetof(options_t, track_value) == OPTION_COUNT - 1, "the track options are consecutive bytes");

/* track_setup_values */
enum {
    VALUE_OBJECT_TILT, VALUE_ARROW_Y, VALUE_ARROW_X, VALUE_BUTTON_TURN, VALUE_BUTTON_X, VALUE_BUTTON2_Y, VALUE_BUTTON2_X, VALUE_BUTTON3_X,
    VALUE_STUNT_TILT, VALUE_BATTLE_TILT, VALUE_UNUSED_A, VALUE_UNUSED_B,
    VALUE_PATH_SCALE, VALUE_LAST_RAISE, VALUE_VERTEX_SCALE, VALUE_UNUSED_C, VALUE_VENUE_TILT, VALUE_HEADING_TILT
};

/* track_screen_names: the resource names, by byte offset */
enum { NAME_BUTTON_TITLE = 4, NAME_CURSOR = 0x14, NAME_A1 = 0x1C, NAME_B1 = 0x20 };

/* the screen records that carry a texture of the pieces */
enum { RECORD_BUTTON_TITLE = 42, RECORD_CURSOR = 43, RECORD_A1 = 44, RECORD_ARROW = 45, RECORD_B1 = 46, RECORD_BUTTON = 47 };

static const f32 identity_matrix[9] = { 1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f };

#define MAT(m) ((f32 (*)[3])(m))
#define CMAT(m) ((const f32 (*)[3])(m))

/* the N64 address of a matrix, for the replay of a recorded call (the identity matrix is the ROM's constant) */
static u32 mat_n64(const f32 *m)
{
    return m == identity_matrix ? 0x8011418Cu : nat_map_n64(m);
}

static void m_scale(const f32 *src, f32 *dst, f32 scale)
{
    NAT_CALL(mat3_scale(mat_n64(src), mat_n64(dst), scale), (mat3_scale)(CMAT(src), MAT(dst), scale));
}

static void m_tilt_x(f32 angle, f32 *m)
{
    NAT_CALL(mat3_tilt_x(angle, mat_n64(m)), (mat3_tilt_x)(angle, MAT(m)));
}

static void m_turn_z(f32 angle, f32 *m)
{
    NAT_CALL(mat3_turn_z(angle, mat_n64(m)), (mat3_turn_z)(angle, MAT(m)));
}

static void m_identity(f32 *m)
{
    NAT_CALL(rom_memcpy(nat_map_n64(m), 0x8011418Cu, 0x24), memcpy(m, identity_matrix, sizeof identity_matrix));
}

/* calls of this file's own functions as the recording has them, under the harness */
static void replay_v0(u32 entry, const char *name)
{
    pp_call_v(entry, "", name, 0);
}

static void replay_v1(u32 entry, const char *name, u32 arg)
{
    pp_call_v(entry, "i", name, 1, pp_ai(arg));
}

static u32 replay_i1(u32 entry, const char *name, u32 arg)
{
    return (u32)pp_call_i(entry, "i", name, 1, pp_ai(arg));
}

/* the last bank of the language resource: the screen's text resources are looked up in banks 0 .. last */
static s8 last_bank(void)
{
    return (s8)(lang.unk_0_0 - 1);
}

static s32 unl_track(s32 idx)
{
    s32 r;

    NAT_CALL(r = (s32)unl_any_track((u32)idx), r = pp_unl_any_track(idx));
    return r;
}

/* the profile slot of a player (the typed handle chain of the pak layer: its first word is the profile object) */
static ProfileRef *profile_of(s32 player)
{
    return (ProfileRef *)NAT_AT(players, player).handle_48;
}

/* the record of the resource a name finds (the model of a venue or a row text) */
static s32 find_name(const u8 *name)
{
    s32 r;

    NAT_CALL(r = (s32)res_record_find_by_name(nat_map_n64(name), 0, (u32)(s32)last_bank(), 1), r = pp_res_record_find_by_name(name, 0, last_bank(), 1));
    return r;
}

/* the scene node handle a resource record makes, placed by the matrix (the node's transform is the record at m) */
static u32 node_make(s32 record, f32 *m, u32 flags)
{
    u32 handle;

    NAT_CALL(handle = sign_extend_call((u32)record, nat_map_n64(m), 0xFFFFFFFFu, flags), handle = (u32)pp_sign_extend_call((u32)record, nat_map_n64(m), -1, flags));
    return handle;
}

/* a text resource (by name) set as the texture of a scene node */
static void node_text_set(u32 handle, const u8 *name)
{
    s16 out;
    u32 tex;

    NAT_CALL(tex = (u32)MBOX_FindTexture_Err(nat_map_n64(name), NAT_FRAME_ADDR(0x48, 0x3E), 0, (u32)(s32)last_bank(), 1),
             tex = nat_map_n64(pp_MBOX_FindTexture_Err((const char *)name, &out, 0, last_bank(), 1)));
    NAT_CALL(scene_node_tex_set((s32)(s16)handle, tex, 0xFFFFFFFFu), pp_scene_node_tex_set((s16)handle, (s32)tex, -1));
}

static void node_colour_set(u32 handle, u32 *colour)
{
    NAT_STAGE_U32V(NAT_FRAME_ADDR(0x48, 0x44), colour, 1);
    NAT_CALL(scene_node_color_set((s32)(s16)handle, NAT_FRAME_ADDR(0x48, 0x44)), (scene_node_color_set)((s16)handle, colour));
}

/* 0 when the venue is not offered or not unlocked; else whether the venue is in the game mode's range (stunt 14..17, 18 alone, battle 6..13, race 0..5) */
s32 fe_track_venue_ok(s32 venue)
{
    u32 first, end;

    if (NAT_AT(track_venue_offered, venue) == 0)
        return 0;
    if (unl_track(venue) == 0)
        return 0;
    switch (game_mode) {
    case 4:
        first = 14;
        end = 18;
        break;
    case 5:
        first = 18;
        end = 19;
        break;
    case 6:
        first = 6;
        end = 14;
        break;
    default:
        first = 0;
        end = 6;
        break;
    }
    if ((u32)venue < first)
        return 0;
    return (u32)venue < end;
}

/* whether row k is shown: the mode's default, then the exceptions (mode 0 row 17: fewer than 3 players; mode 4 rows 5 / 6 / 7: the stunt win type is 1 / 0 / 2;
 * mode 6 rows 9 / 11 / 10: the battle win type is 0 / 0 / 1; row 19 with 1 player: no; row 12: the venue is one of the six tracks; with no attract demo on venue 5
 * only row 0; with the ghost word clear no row 1) */
s32 fe_track_row_ok(s32 k)
{
    s32 mode = game_mode;
    s32 shown = NAT_AT(NAT_AT(track_row_defaults, mode).row, k);

    if (mode == 0 && k == 17)
        shown = num_humans < 3;
    if (mode == 4) {
        if (k == 5)
            shown = options.stunt_win_type == 1;
        if (k == 6)
            shown = options.stunt_win_type == 0;
        if (k == 7)
            shown = options.stunt_win_type == 2;
    }
    if (mode == 6) {
        if (k == 9)
            shown = options.battle_win_type == 0;
        if (k == 11)
            shown = options.battle_win_type == 0;
        if (k == 10)
            shown = options.battle_win_type == 1;
    }
    if (k == 19 && num_humans == 1)
        shown = 0;
    if (k == 12) {
        s32 v = track_index;

        shown = v >= 0;
        if (shown)
            shown = v < TRACK_COUNT;
    }
    if (ATTRACT_MODE == 0 && track_index == 5 && k != 0)
        shown = 0;
    if (car_select_ghost_rows == 0 && k == 1)
        shown = 0;
    return shown;
}

static s32 venue_ok(s32 v)
{
    s32 r;

    NAT_CALL(r = (s32)replay_i1(0x8038B834u, "fe_track_venue_ok", (u32)v), r = fe_track_venue_ok(v));
    return r;
}

static s32 row_ok(s32 k)
{
    s32 r;

    NAT_CALL(r = (s32)replay_i1(0x8038ACB0u, "fe_track_row_ok", (u32)k), r = fe_track_row_ok(k));
    return r;
}

/* the 48 screen records without an object get one (their text resource as a scene node); then the pieces: the button title, the cursor, the A1 / B1 buttons and the arrow
 * get their texts and transforms */
void fe_track_screen_objects(void)
{
    u32 colour = track_row_node_color;
    f32 tilt;
    f32 y, z;
    fe_ovl_track_rows_t *rec;
    s32 i;

    for (i = 0; i < SCREEN_RECORDS; i++) {
        u32 kind, flags, handle;
        s32 record;

        rec = &fe_ovl_track_rows[i];
        if ((s32)rec->handle != -1)
            continue;
        m_identity(rec->matrix);
        kind = rec->kind;
        record = find_name(NAT_AT(track_row_names, kind));
        flags = kind == 0 || kind == 1 || kind == 2 ? 0x42000u : 0;
        handle = node_make(record, rec->matrix, flags);
        rec->handle = handle;
        node_colour_set(handle, &colour);
    }
    node_text_set(fe_ovl_track_rows[RECORD_BUTTON_TITLE].handle, &track_screen_names[NAME_BUTTON_TITLE]);
    rec = &fe_ovl_track_rows[RECORD_BUTTON_TITLE];
    m_identity(rec->matrix);
    tilt = track_setup_values[VALUE_OBJECT_TILT];
    m_tilt_x(tilt, rec->matrix);
    rec->y = 115.0f;
    rec->x = 0.0f;
    rec->z = 200.0f;
    node_text_set(fe_ovl_track_rows[RECORD_CURSOR].handle, &track_screen_names[NAME_CURSOR]);
    node_text_set(fe_ovl_track_rows[RECORD_A1].handle, &track_screen_names[NAME_A1]);
    rec = &fe_ovl_track_rows[RECORD_A1];
    m_identity(rec->matrix);
    m_tilt_x(tilt, rec->matrix);
    z = 100.0f;
    y = track_setup_values[VALUE_ARROW_Y];
    rec->z = z;
    rec->y = y;
    rec->x = track_setup_values[VALUE_ARROW_X];
    m_scale(rec->matrix, rec->matrix, 0.5f);
    rec = &fe_ovl_track_rows[RECORD_ARROW];
    m_identity(rec->matrix);
    m_tilt_x(tilt, rec->matrix);
    m_turn_z(track_setup_values[VALUE_BUTTON_TURN], rec->matrix);
    rec->y = y;
    rec->z = z;
    rec->x = track_setup_values[VALUE_BUTTON_X];
    node_text_set(fe_ovl_track_rows[RECORD_B1].handle, &track_screen_names[NAME_B1]);
    rec = &fe_ovl_track_rows[RECORD_B1];
    m_identity(rec->matrix);
    m_tilt_x(tilt, rec->matrix);
    y = track_setup_values[VALUE_BUTTON2_Y];
    rec->z = z;
    rec->y = y;
    rec->x = track_setup_values[VALUE_BUTTON2_X];
    m_scale(rec->matrix, rec->matrix, 0.5f);
    rec = &fe_ovl_track_rows[RECORD_BUTTON];
    m_identity(rec->matrix);
    m_tilt_x(tilt, rec->matrix);
    rec->y = y;
    rec->z = z;
    rec->x = track_setup_values[VALUE_BUTTON3_X];
    track_objects_ready = 1;
    fe_ovl.track_select_snap_rows = 1;
    NAT_CALL(view_records_reset_all(), pp_view_records_reset_all());
}

/* a host buffer for a block the game heap handed out at n64 (the display list and vertex data are output, not state: the block is registered at its N64 address) */
static u8 *block_new(u32 n64, u32 size)
{
    u8 *host = (u8 *)calloc(1, size);

    nat_foreign_add(n64, size, host, size, 0, 0, "track venue block");
    return host;
}

/* a block of `size` bytes (and 7 to align) from the game heap: the block's host buffer, and the buffer at the next 8-byte boundary of its N64 address */
static u8 *heap_block(u32 size, u8 **aligned)
{
    u32 n64;
    u8 *host;

    NAT_CALL(n64 = (u32)heap_alloc(0, size + 7), n64 = pp_heap_alloc(NULL, size + 7));
    host = block_new(n64, size + 7);
    *aligned = host + (((n64 + 7u) & ~7u) - n64);
    return host;
}

/* the model level a string record names: level 0 of the model (the loader's record) in the bank table */
static NlModelLevel *model_level(s32 record)
{
    return &NAT_AT(model_tabs, record >> 10).ptr[record & 0x3FF].level[0];
}

static void level_save(TrackSavedLevel *saved, const NlModelLevel *level)
{
    saved->tex = level->tex;
    saved->flags = level->flags;
    saved->dist = level->dist;
    saved->dl = level->dl;
    saved->vtx = level->vtx;
}

static void level_set(NlModelLevel *level, const TrackVenueDl *rec)
{
    level->tex = rec->tex;
    level->flags = rec->flags;
    level->dist = rec->dist;
    level->dl = (u8 *)rec->dl;
    level->vtx = (u8 *)rec->verts;
}

/* a venue object (arena or track model) for venue v if it has none: the string record -> a scene node placed by the venue's matrix, scaled and tilted, at pos */
static void venue_object_make(s32 v, s32 record, f32 scale, f32 tilt, const f32 *pos)
{
    fe_ovl_track_venues_t *rec = &NAT_AT(fe_ovl_track_venues, v);

    rec->handle = (s32)node_make(record, rec->matrix, 0);
    m_scale(identity_matrix, rec->matrix, scale);
    m_tilt_x(tilt, rec->matrix);
    rec = &NAT_AT(fe_ovl_track_venues, track_index);
    rec->pos_x = pos[0];
    rec->pos_y = pos[1];
    rec->pos_z = pos[2];
}

/* the arena objects of the game modes 4 and 6: venues first .. end - 1 (track_index is the loop counter), each unlocked one without an object gets one */
static void arena_objects(s32 first, s32 end, f32 tilt, f32 scale, const f32 *pos)
{
    s32 saved = track_index;
    s32 v;

    track_index = (s8)first;
    v = track_index;
    if (v < end) {
        do {
            s32 ok = unl_track(v);

            v = track_index;
            if (ok != 0 && (s32)NAT_AT(fe_ovl_track_venues, v).handle == -1) {
                venue_object_make(v, find_name(NAT_AT(track_venue_name, v)), scale, tilt, pos);
                v = track_index;
            }
            track_index = (s8)(v + 1);
            v = track_index;
        } while (v < end);
    }
    track_index = (s8)saved;
}

#define CORNERS 8

/* the ribbon of one venue's track outline: one quad per segment (4 vertices; 8 for the last segment, which also closes the loop), a G_VTX and four G_TRI2 per quad.
 * center_x / center_z are the path's centre in the map, center_y the height offset; the cursor of the vertex block is *vertices, the display list continues at cmd. */
static GfxCmd *build_ribbon(VtxRec **vertices, GfxCmd *cmd, f32 center_x, f32 center_z, f32 center_y)
{
    const RoadPoint *pts;
    s32 rows = fe_ovl.track_select_vertex_rows;
    s32 seg = 0;
    s32 first_vertex = 0;       /* index of the segment's first vertex in the block */
    VtxRec *vtx = *vertices;

    if (rows <= 0)
        return cmd;
    do {
        u32 net = map_net;
        s32 prev_i, cur_i, next_i, after_i;
        const RoadPoint *cur, *next;
        f32 cx, cz, nx, nz, px, pz, ax, az;
        f32 dz, len_prev, len_cur, len_next;
        f32 ca, cb, cc, cd, ce, cg;
        f32 hx, hz, hx2, hz2, bottom;
        f32 corner[CORNERS][3];
        f32 raise_value, scale_value;
        s32 last_corner, min_y;
        s32 i;
        s32 last;

        if (seg > 0)
            prev_i = (s32)(net * (u32)(seg - 1)) / rows;
        else
            prev_i = -1;
        cur_i = (s32)(net * (u32)seg) / rows;
        if (seg < rows - 1) {
            next_i = (s32)(net * (u32)(seg + 1)) / rows;
        } else {
            next_i = (s32)gate_road_cross_find((u32)(s32)cp_hdr.loop_checkpoint);
            rows = fe_ovl.track_select_vertex_rows;
        }
        if (seg < rows - 2)
            after_i = (s32)(map_net * (u32)(seg + 2)) / rows;
        else
            after_i = -1;
        pts = route_pts->pts;
        cur = &pts[cur_i];
        next = &pts[next_i];
        cx = (f32)cur->x + center_x;
        cz = (f32)cur->z + center_z;
        nx = (f32)next->x + center_x;
        nz = (f32)next->z + center_z;
        dz = nz - cz;
        if (prev_i != -1) {
            px = (f32)pts[prev_i].x + center_x;
            pz = (f32)pts[prev_i].z + center_z;
        } else {
            px = cx - (nx - cx);
            pz = cz - dz;
        }
        if (after_i != -1) {
            ax = (f32)pts[after_i].x + center_x;
            az = (f32)pts[after_i].z + center_z;
        } else {
            ax = (nx - cx) + nx;
            az = dz + nz;
        }
        /* the corner offsets: half the sum of the unit normals of the two segments at each end, times 100 */
        min_y = track_bounds.min_y;
        {
            f32 dx_back = cx - nx;           /* cur - next */
            f32 dx_prev = px - cx;           /* prev - cur */
            f32 dz_prev = cz - pz;           /* cur - prev */
            f32 dx_far = nx - ax;            /* next - after */
            f32 dz_far = az - nz;            /* after - next */

            len_prev = sqrtf(dx_prev * dx_prev + dz_prev * dz_prev);
            len_cur = sqrtf(dx_back * dx_back + dz * dz);
            len_next = sqrtf(dx_far * dx_far + dz_far * dz_far);
            ca = (dz * 100.0f) / len_cur;
            cb = (dz_prev * 100.0f) / len_prev;
            cc = (dx_back * 100.0f) / len_cur;
            cd = (dx_prev * 100.0f) / len_prev;
            hx = (cb + ca) / 2.0f;
            hz = (cd + cc) / 2.0f;
            ce = (dz_far * 100.0f) / len_next;
            cg = (dx_far * 100.0f) / len_next;
            hx2 = (ca + ce) / 2.0f;
            hz2 = (cc + cg) / 2.0f;
        }
        bottom = ((f32)min_y + center_y) - 50.0f;
        corner[0][0] = hx + cx;
        corner[0][1] = ((f32)cur->y + center_y) + 50.0f;
        corner[0][2] = hz + cz;
        corner[1][0] = cx - hx;
        corner[1][1] = ((f32)cur->y + center_y) + 50.0f;
        corner[1][2] = cz - hz;
        corner[2][0] = cx - hx;
        corner[2][1] = bottom;
        corner[2][2] = cz - hz;
        corner[3][0] = hx + cx;
        corner[3][1] = bottom;
        corner[3][2] = hz + cz;
        corner[4][0] = hx2 + nx;
        corner[4][1] = ((f32)next->y + center_y) + 50.0f;
        corner[4][2] = hz2 + nz;
        corner[5][0] = nx - hx2;
        corner[5][1] = ((f32)next->y + center_y) + 50.0f;
        corner[5][2] = nz - hz2;
        corner[6][0] = nx - hx2;
        corner[6][1] = bottom;
        corner[6][2] = nz - hz2;
        corner[7][0] = hx2 + nx;
        corner[7][1] = bottom;
        corner[7][2] = hz2 + nz;
        last = seg == rows - 1;
        if (last) {
            /* the last segment: the first four corners raised */
            raise_value = track_setup_values[VALUE_LAST_RAISE];
            corner[0][1] = corner[0][1] + raise_value;
            corner[1][1] = corner[1][1] + raise_value;
            corner[2][1] = corner[2][1] + raise_value;
            corner[3][1] = corner[3][1] + raise_value;
        }
        scale_value = track_setup_values[VALUE_VERTEX_SCALE];
        for (i = 0; i < CORNERS; i++) {
            corner[i][0] = corner[i][0] * scale_value;
            corner[i][1] = corner[i][1] * scale_value;
            corner[i][2] = corner[i][2] * scale_value;
        }
        last_corner = last ? 8 : 4;
        for (i = 0; i < last_corner; i++) {
            vtx->ob[0] = pp_f2i_s16(corner[i][0] * 16.0f);
            vtx->ob[1] = pp_f2i_s16(corner[i][1] * 16.0f);
            vtx->ob[2] = pp_f2i_s16(corner[i][2] * 16.0f);
            vtx->flag = 0x8000;
            vtx->tc[0] = 0;
            vtx->tc[1] = 0;
            vtx->color[0] = track_ribbon_colour[0];
            vtx->color[1] = track_ribbon_colour[1];
            vtx->color[2] = track_ribbon_colour[2];
            vtx->color[3] = track_ribbon_colour[3];
            vtx++;
        }
        {
            u32 block = nat_map_n64(NAT_AT(track_vertex_src, track_index));

            if (last) {
                cmd->w0 = 0x01004008u;
                cmd->w1 = block + ((u32)first_vertex << 4);
                cmd++;
                cmd->w0 = 0x01004010u;
                cmd->w1 = block;
                cmd++;
            } else {
                cmd->w0 = 0x01008010u;
                cmd->w1 = block + ((u32)first_vertex << 4);
                cmd++;
            }
        }
        cmd->w0 = 0x06000802u;
        cmd->w1 = 0x000A0208u;
        cmd++;
        cmd->w0 = 0x06020A04u;
        cmd->w1 = 0x000C040Au;
        cmd++;
        cmd->w0 = 0x06040C06u;
        cmd->w1 = 0x000E060Cu;
        cmd++;
        cmd->w0 = 0x06060E00u;
        cmd->w1 = 0x0008000Eu;
        cmd += 2;
        rows = fe_ovl.track_select_vertex_rows;
        seg++;
        first_vertex += 4;
    } while (seg < rows);
    *vertices = vtx;
    return cmd;
}

/* the venue models of the carousel: arenas of the modes 4 / 6, else for each unlocked track its path (resource 0x9E + track), a model with the outline's display list and vertices,
 * the venue object when it has none; then the heading. track_index is the loop counter (restored at the end). */
void fe_track_venue_models(void)
{
    s32 mode = game_mode;

    if (mode == 4) {
        arena_objects(14, 18, track_setup_values[VALUE_STUNT_TILT], 1.0f, track_stunt_pos);
    } else if (mode == 6) {
        arena_objects(6, 14, track_setup_values[VALUE_BATTLE_TILT], 1.0f, track_battle_pos);
    } else if (mode != 5) {
        s32 saved = track_index;
        s32 v;
        s32 record;
        NlModelLevel *level;
        TrackVenueDl *dl_rec;

        track_index = 0;
        v = track_index;
        if (v < TRACK_COUNT) {
            do {
                s32 ok = unl_track(v);

                v = track_index;
                if (ok != 0) {
                    s32 handle;
                    s32 map_max_x, map_min_x, map_max_z_value, map_min_z_value, y_max, y_min;
                    f32 center_x, center_z, center_y;
                    s32 extent;
                    u8 *raw, *aligned;
                    u32 size;
                    GfxCmd *dl;
                    VtxRec *vertices;
                    GfxCmd *end;

                    if (v >= 0 && v < TRACK_COUNT) {
                        handle = (s32)res_request((u32)v + TRACK_RESOURCE_BASE, 0, 0, 0, 0);
                        track_venue_resource = handle;
                        NAT_CALL(track_blob = res_slot_data_get((u32)handle), track_blob = pp_res_slot_data_get(handle));
                        NAT_CALL(gate_table_load(), pp_gate_table_load());
                        NAT_CALL(road_data_load(), pp_road_data_load());
                        v = track_index;
                    } else {
                        track_venue_resource = -1;
                    }
                    /* the path's centre and the scale that fits it */
                    map_max_x = map_max;
                    map_min_x = map_min;
                    map_max_z_value = MAP_MAX_Z;
                    map_min_z_value = MAP_MIN_Z;
                    center_x = (f32)(-(map_max_x + map_min_x) / 2);
                    y_max = track_bounds.max_y;
                    y_min = track_bounds.min_y;
                    center_z = (f32)(-(map_max_z_value + map_min_z_value) / 2);
                    center_y = (f32)(-(y_max + y_min) / 2);
                    {
                        s32 width = map_max_x - map_min_x;
                        s32 depth = map_max_z_value - map_min_z_value;

                        extent = depth < width ? width : depth;
                    }
                    NAT_AT(fe_ovl_track_venues, v).scale_target = track_setup_values[VALUE_PATH_SCALE] / (f32)extent;
                    record = find_name(NAT_AT(track_venue_name, v));
                    level = model_level(record);
                    level_save(&NAT_AT(track_saved_levels, track_index), level);
                    size = ((u32)fe_ovl.track_select_vertex_rows << 6) + 0x40;
                    raw = heap_block(size, &aligned);
                    v = track_index;
                    NAT_AT(track_vertex_src, v) = raw;
                    NAT_AT(track_venue_dl, v).verts = (VtxRec *)aligned;
                    vertices = (VtxRec *)aligned;
                    size = (u32)fe_ovl.track_select_vertex_rows * 40u + 0x38;
                    raw = heap_block(size, &aligned);
                    v = track_index;
                    NAT_AT(track_dl_src, v) = raw;
                    dl = (GfxCmd *)aligned;
                    NAT_AT(track_venue_dl, v).dl = dl;
                    dl[0].w0 = 0xD7000000u;
                    dl[0].w1 = 0xFFFFFFFFu;
                    dl[1].w0 = 0xE7000000u;
                    dl[1].w1 = 0;
                    dl[2].w0 = 0xE200001Cu;
                    dl[2].w1 = 0xC8112230u;
                    dl[3].w0 = 0xFCFFFFFFu;
                    dl[3].w1 = 0xFFFE7C38u;
                    end = build_ribbon(&vertices, dl + 4, center_x, center_z, center_y);
                    end[0].w0 = 0xD7000002u;
                    end[0].w1 = 0xFFFFFFFFu;
                    end[1].w0 = 0xDF000000u;
                    end[1].w1 = 0;
                    dl_rec = &NAT_AT(track_venue_dl, track_index);
                    dl_rec->flags = 0;
                    dl_rec->tex = 0;
                    dl_rec->dist = 0.0f;
                    level_set(level, dl_rec);
                    v = track_index;
                    if ((s32)NAT_AT(fe_ovl_track_venues, v).handle == -1)
                        venue_object_make(v, record, 1.0f, track_setup_values[VALUE_VENUE_TILT], track_race_pos);
                    if (track_venue_resource != -1) {
                        NAT_CALL(res_slot_release((u32)track_venue_resource), (res_slot_release)(track_venue_resource));
                        v = track_index;
                    }
                    track_venue_resource = -1;
                }
                track_index = (s8)(v + 1);
                v = track_index;
            } while (v < TRACK_COUNT);
        }
        track_index = (s8)saved;
        /* the heading (venue 19, model record 6) */
        record = find_name(NAT_AT(track_venue_name, VENUE_HEADING));
        level = model_level(record);
        level_save(&NAT_AT(track_saved_levels, STATE_HEADING), level);
        {
            u8 *raw, *aligned;
            u32 rows = (u32)fe_ovl.track_select_vertex_rows;

            raw = heap_block((rows << 6) + 0x40, &aligned);
            track_vertex_block = (VtxRec *)raw;
            NAT_AT(track_venue_dl, STATE_HEADING).verts = (VtxRec *)aligned;
            raw = heap_block(rows * 5u * 8u + 0x38, &aligned);
            track_dl_block = raw;
            NAT_AT(track_venue_dl, STATE_HEADING).dl = (GfxCmd *)aligned;
        }
        dl_rec = &NAT_AT(track_venue_dl, STATE_HEADING);
        dl_rec->flags = 0;
        dl_rec->tex = 0;
        dl_rec->dist = 0.0f;
        level_set(level, dl_rec);
        if ((s32)NAT_AT(fe_ovl_track_venues, VENUE_HEADING).handle == -1)
            venue_object_make(VENUE_HEADING, record, 1.0f, track_setup_values[VALUE_HEADING_TILT], track_heading_pos);
    }
    fe_ovl_803B9A84.track_select_models_built = 1;
    fe_ovl.track_select_phase = 0.0f;
}

/* the profile's track for the mode (a registry call: the native function takes the profile chain as a view the thunk builds) */
static s32 profile_track(s32 mode)
{
    s32 r;

    r = profile_track_get(nat_map_n64(NAT_AT(players, 0).handle_48), (u32)mode);
    return r;
}

static void profile_track_store(s32 player, s32 mode, u32 value)
{
    NAT_CALL(profile_track_set(nat_map_n64(NAT_AT(players, player).handle_48), (u32)mode, value), pp_profile_track_set(profile_of(player), mode, (u8)value));
}

static s32 profile_option(s32 player, u32 selector)
{
    s32 r;

    NAT_CALL(r = profile_option_get(nat_map_n64(NAT_AT(players, player).handle_48), selector), r = pp_profile_option_get(profile_of(player), (u8)selector));
    return r;
}

/* the first venue of a game mode's group (stunt 14, the single arena 18, battle 6, race 0) */
static s32 mode_base(s32 mode)
{
    return mode == 4 ? 14 : mode == 5 ? 0x12 : mode == 6 ? 6 : 0;
}

/* the screen's set-up from the race options: the rows, the venue models and objects, the venue of the selection (from the profile, or the circuit's track), the carousel
 * records (venue, slot offset and x of each accepted venue; x starts at 0, steps -100 and wraps), the list camera and spin */
void fe_track_setup(void)
{
    s32 mode;
    s32 i, v;
    f32 x_run;
    s8 *const settings = &options.track_value;   /* the 20 option bytes 0x15 .. 0x28 are consecutive members */

    track_row_cursor = 0;
    track_row_top = 0;
    track_list_moving = 0;
    fe_ovl_803B9A84.track_select_shown_venue = 0xFFFFFFFFu;
    track_row_count = 0;
    for (i = 0; i < ROW_COUNT; i++) {
        s32 n;

        if (row_ok(i) == 0)
            continue;
        n = track_row_count;
        NAT_AT(fe_ovl_track_select, n).row_kind = (s16)i;
        track_row_count = (s16)(n + 1);
    }
    NAT_CALL(replay_v0(0x8038CD14u, "fe_track_venue_models"), fe_track_venue_models());
    mode = game_mode;
    if (mode == 3) {
        u8 b = NAT_AT(circuit_schedule, circuit.race_index).track;

        track_index = (s8)b;
        track_list_venue = (s8)b;
    } else {
        s32 venue;

        v = profile_track(mode);
        track_index = (s8)(u8)(v + mode_base(mode));
        venue = track_index;
        track_list_venue = (s16)venue;
        if (venue_ok(venue) == 0) {
            mode = game_mode;
            if (mode == 4) {
                track_index = 14;
                track_list_venue = 14;
            } else if (mode == 5) {
                track_index = 0x12;
                track_list_venue = 0x12;
            } else if (mode == 6) {
                track_index = 6;
                track_list_venue = track_index;
            } else {
                track_index = 0;
                track_list_venue = 0;
            }
        }
        if (num_humans > 0) {
            i = 0;
            do {
                u32 md = (u32)game_mode;
                s32 vv = track_index;

                profile_track_store(i, (s32)md, (u32)(vv - mode_base((s32)md)) & 0xFFu);
                i++;
            } while (i < num_humans);
        }
        for (i = 0; i < OPTION_COUNT; i++)
            settings[i] = (s8)profile_option(0, (u32)(OPTION_FIRST + i) & 0xFFu);
    }
    init_state_begin();
    NAT_CALL(view_frame_quads_create(), pp_view_frame_quads_create());
    NAT_CALL(replay_v0(0x8038C93Cu, "fe_track_screen_objects"), fe_track_screen_objects());
    {
        Blit *blit;
        u32 handle;

        NAT_CALL(handle = (u32)NewMultiBlit(0, 0, nat_map_n64(track_blit_descriptors), BLIT_DESCRIPTORS),
                 (blit = pp_NewMultiBlit(0, 0, track_blit_descriptors, BLIT_DESCRIPTORS), handle = nat_map_n64(blit)));
        fe_ovl.track_select_blit = handle;
    }
    /* the selection's index among the accepted venues */
    {
        s32 idx = 0;

        for (v = 0; v < VENUE_COUNT; v++) {
            if (venue_ok(v) == 0)
                continue;
            if (v == track_index) {
                track_carousel_index = (s16)idx;
                break;
            }
            idx++;
        }
    }
    /* the carousel records */
    x_run = 0.0f;
    i = 0;
    track_carousel_count = VENUE_COUNT;
    for (v = 0; v != VENUE_COUNT; v++) {
        s32 n, cnt, a0, w;
        fe_ovl_track_carousel_t *rec;
        f32 x;

        if (venue_ok(v) == 0)
            continue;
        n = track_carousel_index;
        rec = &NAT_AT(fe_ovl_track_carousel, i);
        rec->slot = (u8)(i - n);
        a0 = (s8)rec->slot;
        rec->venue = (s8)v;
        if (a0 < 0)
            rec->slot = (u8)(a0 + track_carousel_count);
        cnt = track_carousel_count;
        if (i == n)
            rec->x = 0.0f;
        else if (n < cnt / 2)
            rec->x = (f32)(s32)((u32)n * 100u) + x_run;
        else
            rec->x = x_run - (f32)(s32)((u32)(cnt - n) * 100u);
        x_run = x_run - 100.0f;
        x = rec->x;
        rec->y = -5.0f;
        rec->z = 0.0f;
        i++;
        rec->x_home = x;
        w = (s32)((u32)cnt * 100u);
        if (x_run < (f32)-(w / 2))
            x_run = x_run + (f32)w;
    }
    {
        s32 n = track_carousel_index;
        s32 venue;
        f32 camera_y;

        track_list_camera[0] = 0.0f;
        venue = NAT_AT(fe_ovl_track_carousel, n).venue;
        camera_y = NAT_AT(track_venue_camera_y, venue);
        track_list_camera[2] = 0.0f;
        track_list_camera[1] = camera_y - 5.0f;
        NAT_CALL(replay_v1(0x8038A634u, "fe_track_8038A634", 1), fe_track_light(1));
    }
    {
        s32 b = SPIN_STEP;
        s32 step = b != 0 ? b * 5 : 1;
        s32 angle = track_spin_angle + step;

        if (angle < 0)
            angle += 0x800;
        if (angle >= 0x800)
            angle -= 0x800;
        track_spin_angle = (u16)(s16)angle;
        track_spin_fraction = 0;
    }
    NAT_CALL(view_record_reset(1), pp_view_record_reset(1));
    NAT_CALL(view_records_update(), pp_view_records_update());
    NAT_CALL(controller_and_player_input_clear(), (controller_and_player_input_clear)());
    fe_ovl.track_select_set_up = 1;
    v = track_index;
    fe_ovl_803B9A84.track_select_shown_venue = 0xFFFFFFFFu;
    fe_ovl_803B9A84.track_select_target_venue = (u32)v;
    track_venue_blend = 0.0f;
}

/* dispatch entries (origin 'A': image-A ports) */
static PPRet t_setup(const PPArg *a) { PPRet r; memset(&r, 0, sizeof r); (void)a; fe_track_setup(); return r; }
static PPRet t_venue_ok(const PPArg *a) { PPRet r; memset(&r, 0, sizeof r); r.i = (u32)fe_track_venue_ok((s32)a[0].v.i); return r; }
static PPRet t_row_ok(const PPArg *a) { PPRet r; memset(&r, 0, sizeof r); r.i = (u32)fe_track_row_ok((s32)a[0].v.i); return r; }
static PPRet t_objects(const PPArg *a) { PPRet r; memset(&r, 0, sizeof r); (void)a; fe_track_screen_objects(); return r; }
static const PPPortInfo e_setup = { "fe_track_setup", 0x8038DFECu, "", 'v', 32, t_setup, 'A' };
static const PPPortInfo e_venue_ok = { "fe_track_venue_ok", 0x8038B834u, "i", 'i', 32, t_venue_ok, 'A' };
static const PPPortInfo e_row_ok = { "fe_track_row_ok", 0x8038ACB0u, "i", 'i', 32, t_row_ok, 'A' };
static PPRet t_models(const PPArg *a) { PPRet r; memset(&r, 0, sizeof r); (void)a; fe_track_venue_models(); return r; }
static const PPPortInfo e_models = { "fe_track_venue_models", 0x8038CD14u, "", 'v', 32, t_models, 'A' };
static const PPPortInfo e_objects = { "fe_track_screen_objects", 0x8038C93Cu, "", 'v', 32, t_objects, 'A' };
const PPPortInfo *const fe10_tracksetup_entries[] = { &e_setup, &e_venue_ok, &e_row_ok, &e_objects, &e_models, NULL };

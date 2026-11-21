/*
 * fe10_carfns1 — helper functions of the car-select screen.
 *
 * fe_car_leave releases the screen's resources and boxes; fe_car_ghosts clears the ghost slots (ghost_binds) and sets up which players' cars are shown; fe_car_stat_factors computes the four
 * stat products per player from the option bytes and the factor tables; fe_car_row_ok tells whether a row kind is offered to a player; fe_car_rows_build collects the offered row kinds of a player;
 * fe_car_rows_setup lays out the row elements; fe_car_ghost_next steps the ghost cursor through the ghost list; fe_car_rows_update animates the rows of the player's option list;
 * fe_car_slots_reset and fe_car_models_reset reset the slot records and the 52 model records.
 *
 * Native: a player's rows are car_select_screens[p] (CarSelectElement: scene node, highlight level, matrix, position, fade), the option rows are the kinds in
 * car_select_row_kinds[p], the saved-ghost slots are sbase[0..2] and the list of ghosts the PakEntrySlot list ghost_refs_b (a slot's entry is the ghost's
 * PakEntry, whose first member links to the next slot); the slots shown are ghost_binds[], ghost_binds[1..3] being the list cursors. The layout constants
 * the overlay holds (row window, highlight, title pieces) are the arrays car_select_*_layout, the texture names strings of car_select_texture_names. Every callee
 * is called directly. fe_car_rows_setup takes the player as its argument (the original reads the byte of its caller's frame).
 *
 * ROM: 0x8039D05C (676 bytes)  fe_car_leave
 * ROM: 0x803A0498 (2880 bytes)  fe_car_ghosts
 * ROM: 0x8039D300 (404 bytes)  fe_car_stat_factors
 * ROM: 0x8039D494 (528 bytes)  fe_car_row_ok
 * ROM: 0x8039E3BC (136 bytes)  fe_car_rows_build
 * ROM: 0x8039FF04 (1428 bytes)  fe_car_rows_setup
 * ROM: 0x8039E200 (444 bytes)  fe_car_ghost_next
 * ROM: 0x8039156C (116 bytes)  fe_car_slots_reset
 * ROM: 0x80391470 (252 bytes)  fe_car_models_reset
 * ROM: 0x8039D6A4 (2908 bytes)  fe_car_rows_update
 
 *
 * dc-direct: 0x8008AD04=libc/strcmp.c, 0x8008AE8C=render/scene_node_hide.c, 0x8008B0D8=render/scene_node_show.c, 0x8008B32C=math/mat3_scale.c, 0x8008D870=render/scene_node_tex_set.c, 0x8008E06C=render/scene_node_color_set.c, 0x8008E398=math/sign_extend_call.c, 0x80090254=render/scene_node_release_one.c, 0x80091C04=audio/snd_free.c, 0x80092E2C=frontend/res_record_find_by_name.c, 0x800A4AC4=memory/res_release_by_id.c, 0x800A5A40=camera/viewport_fullscreen_set.c, 0x800A5B3C=render/scene_reset.c, 0x800B24EC=hud/MBOX_FindTexture_Err.c, 0x800B358C=hud/RemoveBlit.c, 0x800B557C=audio/view_frame_quads_free.c, 0x800B5898=math/mat3_tilt_x.c, 0x800B5940=math/mat3_turn_z.c, 0x800B82C8=objects/view_records_reset_all.c, 0x800CBE8C=frontend/ghost_entry_images_release.c, 0x800CC804=frontend/ghost_slot_bind_back_select.c, 0x800DC720=audio/ui_box_release.c
 */
#include "runtime/pp_rt.h"
#include <math.h>
#include <string.h>
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "native/nat_stage.h"
#include "native/nat_ghost.h"
#include "rom_calls.h"
#undef scene_node_release_one      /* the converted functions, called directly */
#undef RemoveBlit
#undef viewport_fullscreen_set
#undef scene_node_color_set
#undef scene_node_hide
#undef scene_node_show
#undef mat3_tilt_x
#undef mat3_scale
#undef mat3_turn_z

void pp_res_release_by_id(s32 a);
void pp_ui_box_release(arr_80116DE4_t *box);
void scene_node_release_one(s16 index);
void RemoveBlit(Blit *blit);
void pp_view_frame_quads_free(void);
void viewport_fullscreen_set(void);
void pp_scene_reset(void);
void pp_snd_free(s32 h);
s32 pp_strcmp(const u8 *s1, const u8 *s2);
s32 pp_ghost_slot_bind_back_select(PakEntrySlot *h);
void pp_ghost_entry_images_release(PakEntrySlot *h);
void *pp_MBOX_FindTexture_Err(const char *name, s16 *out, s8 lo, s8 hi, s32 err);
s32 pp_res_record_find_by_name(const u8 *name, s8 first, s8 last, s8 complain);
s32 pp_sign_extend_call(u32 value, u32 data, s32 index, u32 flags);
void scene_node_color_set(s16 index, const u32 *color);
void scene_node_hide(s32 node, s32 mode, u32 views);
void scene_node_show(s32 node, s32 mode, u32 views);
void pp_scene_node_tex_set(s16 node_index, s32 value, s32 word);
void mat3_tilt_x(f32 angle, f32 (*uv)[3]);
void mat3_scale(const f32 (*src)[3], f32 (*dst)[3], f32 scale);
void mat3_turn_z(f32 angle, f32 (*uv)[3]);
void pp_view_records_reset_all(void);

void fe_car_leave(void);
void fe_car_ghosts(void);
void fe_car_stat_factors(s32 p);
s32 fe_car_row_ok(s32 k, s32 p);
void fe_car_rows_build(s32 p);
void fe_car_rows_setup(s32 player);
PakEntrySlot *fe_car_ghost_next(PakEntrySlot *cursor, s32 d);
void fe_car_models_reset(void);
void fe_car_rows_update(s32 p);

#define EXPANSION_PAK unk_80156994          /* set by heap_system_init when the machine has more than 4 MB of RAM */
#define CHEAT_TIRE_SCALING unk_801407D0     /* the cheats screen's item 19 */
#define FIELD_OF_VIEW unk_80154188.unk_0_f32  /* the field of view, the float of the record one past the last car */
#define LANGUAGE lang.unk_0_0               /* the language byte: 1 .. n */

#define ROW_COUNT 19                         /* the option rows of a player */
#define TITLE_BANNER 0                       /* indexes into CarSelectScreen.titles */
#define TITLE_TURNTABLE 1
#define TITLE_READY_A 2
#define TITLE_READY_B 3
#define TITLE_ALL_READY_A 4
#define TITLE_ALL_READY_B 5
#define SCENE_NODE_NONE (-1)
#define VIEWS_ALL 15u
#define GHOST_SLOTS 4
#define PLAYERS 4
#define PARTS 5                              /* colour, transmission, engine, tire, frame */

#define MAX_RELEASE_TEXTURE_ID 0x3E
/* row layout (car_select_row_layout) */
#define ROW_CAMERA_SCALE car_select_row_layout[0]
#define ROW_PITCH car_select_row_layout[1]
#define ROW_X car_select_row_layout[2]
#define ROW_WINDOW_TOP car_select_row_layout[3]
#define ROW_WINDOW_BOTTOM car_select_row_layout[4]
#define ROW_FOCAL car_select_row_layout[5]
#define ROW_PLANE_DEPTH car_select_row_layout[6]
/* highlight and turntable (car_select_highlight_layout) */
#define TURNTABLE_PERIOD car_select_highlight_layout[0]
#define TURNTABLE_SCALE car_select_highlight_layout[1]
#define HIGHLIGHT_BASE car_select_highlight_layout[2]
#define HIGHLIGHT_MAX car_select_highlight_layout[3]
#define HIGHLIGHT_RISE car_select_highlight_layout[4]
#define HIGHLIGHT_FALL car_select_highlight_layout[5]
/* the title pieces (car_select_title_layout) */
#define TITLE_TILT car_select_title_layout[0]
#define TEXTURE_BANNER (const char *)&car_select_texture_names[0x00]
#define TEXTURE_TURNTABLE (const char *)&car_select_texture_names[0x10]
#define TEXTURE_READY_A (const char *)&car_select_texture_names[0x18]
#define TEXTURE_ALL_READY (const char *)&car_select_texture_names[0x1C]
#define TEXTURE_ROW_ON (const char *)&car_select_texture_names[0x20]
#define TEXTURE_ROW_OFF (const char *)&car_select_texture_names[0x30]

static const f32 identity_matrix[9] = { 1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f };

static f32 (*mat3_of(f32 *m))[3] { return (f32 (*)[3])m; }
static const f32 (*mat3_const_of(const f32 *m))[3] { return (const f32 (*)[3])m; }

/* the address of a texture record, 0 for none (the value the scene node texture call takes) */
static s32 texture_address(const void *texture)
{
    return texture != NULL ? (s32)nat_map_n64(texture) : 0;
}

/* the language index the resource lookups use */
static s8 language_index(void)
{
    return (s8)(LANGUAGE - 1);
}

static void element_release(CarSelectElement *e)
{
    if (e->node == SCENE_NODE_NONE)
        return;
    scene_node_release_one((s16)e->node);
    e->node = SCENE_NODE_NONE;
}

/* ---- 0x8039D05C ---------------------------------------------------------- */
void fe_car_leave(void)
{
    s32 p;
    s32 k;

    pp_res_release_by_id(MAX_RELEASE_TEXTURE_ID);
    if (EXPANSION_PAK != 0) {
        pp_res_release_by_id(0x50);
        pp_res_release_by_id(0x3D);
    } else if (track_index >= 6) {
        pp_res_release_by_id(0x50);
    } else {
        pp_res_release_by_id(0x51);
    }
    for (k = 0; k < PLAYERS; k++) {
        if (car_select_boxes[k].box == NULL)
            continue;
        pp_ui_box_release(car_select_boxes[k].box);
        car_select_boxes[k].box = NULL;
    }
    for (p = 0; p < num_humans; p++) {
        CarSelectScreen *screen = &car_select_screens[(s8)p];
        CarSelectArrowNodes *arrows = &car_select_arrow_nodes[p];

        for (k = 0; k < ROW_COUNT; k++)
            element_release(&screen->rows[k]);
        for (k = 0; k < ROW_COUNT; k++)
            element_release(&screen->echoes[k]);
        for (k = 0; k < 6; k++)
            element_release(&screen->titles[k]);
        car_select_rows_built[(s8)p] = 0;
        for (k = 0; k < 2; k++) {
            if (arrows->node[k] == SCENE_NODE_NONE)
                continue;
            scene_node_release_one((s16)arrows->node[k]);
            arrows->node[k] = SCENE_NODE_NONE;
        }
        if (p <= 0) {
            for (k = 0; k < 11; k++) {
                CarSelectPreview *preview = &car_select_previews[k];

                if (preview->node == -1)
                    continue;
                scene_node_release_one(preview->node);
                preview->node = (s16)0xFFFF;
                preview->shadow = (s16)0xFFFF;
            }
            if (car_select_title_node != SCENE_NODE_NONE) {
                scene_node_release_one((s16)car_select_title_node);
                car_select_title_node = SCENE_NODE_NONE;
            }
        }
    }
    if (car_select_blit != NULL) {
        RemoveBlit(car_select_blit);
        car_select_blit = NULL;
    }
    pp_view_frame_quads_free();
    FIELD_OF_VIEW = 90.0f;
    nplayers = 1;
    viewport_fullscreen_set();
    pp_scene_reset();
    for (p = 0; p < num_humans; p++)
        pp_snd_free(car_select_part_sound[p]);
    car_select_open = 0;
}

/* ---- 0x803A0498 ---------------------------------------------------------- */
/* the lap time of the ghost the list slot n holds */
static f32 slot_time(const PakEntrySlot *n) { return ghost_entry(n)->score; }
/* the ghost entry d is for the venue shown */
static int here(const PakEntry *d) { return track_index == d->track && hhigh == d->hhigh; }
/* the ghost entry d is the profile's own */
static int mine(const PakEntry *d, const ProfileSlot *profile)
{
    if (pp_strcmp(d->name, profile->name) != 0) return 0;
    if (d->ident_a != profile->w12) return 0;
    return d->ident_b == profile->w16;
}
/* fastest-first insert into slots 1..3 (from slot 3 down; the slots below the insert point move down by one): 1 when inserted */
static int insert_fastest_first(PakEntrySlot *n, const PakEntry *d)
{
    s32 s;
    s32 i;

    for (s = 3; s != 0; s--) {
        PakEntrySlot *v = ghost_binds[s].slot;

        if (v != NULL && !(slot_time(v) < d->score)) continue;
        if (pp_ghost_slot_bind_back_select(n) == 0) continue;
        for (i = 1; i < s; i++)
            ghost_binds[i].slot = ghost_binds[i + 1].slot;
        ghost_binds[s].slot = n;
        return 1;
    }
    return 0;
}
/* slowest-last insert into slots 1..3 (from slot 1 up; the slots above move up) */
static int insert_slowest_last(PakEntrySlot *n, const PakEntry *d)
{
    s32 s;
    s32 i;

    for (s = 1; s != 4; s++) {
        PakEntrySlot *v = ghost_binds[s].slot;

        if (v != NULL && !(d->score < slot_time(v))) continue;
        if (pp_ghost_slot_bind_back_select(n) == 0) continue;
        for (i = 3; i > s; i--)
            ghost_binds[i].slot = ghost_binds[i - 1].slot;
        ghost_binds[s].slot = n;
        return 1;
    }
    return 0;
}

/* the places around the best ghost: two faster (picked[0], picked[1]), the best itself (picked[2]), two slower (picked[3], picked[4]) */
enum { FASTER_FAR = 0, FASTER_NEAR = 1, BEST = 2, SLOWER_NEAR = 3, SLOWER_FAR = 4, PICKED_COUNT = 5 };

/* the ghost n (entry d) among the neighbours of the best ghost b */
static void neighbour(PakEntrySlot *picked[PICKED_COUNT], PakEntrySlot *n, const PakEntry *d, const PakEntrySlot *b)
{
    f32 time = d->score;

    if (time < slot_time(b)) {
        PakEntrySlot *near = picked[FASTER_NEAR];
        PakEntrySlot *far;

        if (near == NULL || slot_time(near) < time) {
            if (pp_ghost_slot_bind_back_select(n) == 0) return;
            picked[FASTER_FAR] = picked[FASTER_NEAR];
            picked[FASTER_NEAR] = n;
            return;
        }
        far = picked[FASTER_FAR];
        if (far != NULL && !(slot_time(far) < time)) return;
        if (pp_ghost_slot_bind_back_select(n) == 0) return;
        picked[FASTER_FAR] = n;
    } else {
        PakEntrySlot *near = picked[SLOWER_NEAR];
        PakEntrySlot *far;

        if (near == NULL || time < slot_time(near)) {
            if (pp_ghost_slot_bind_back_select(n) == 0) return;
            picked[SLOWER_FAR] = picked[SLOWER_NEAR];
            picked[SLOWER_NEAR] = n;
            return;
        }
        far = picked[SLOWER_FAR];
        if (far != NULL && !(time < slot_time(far))) return;
        if (pp_ghost_slot_bind_back_select(n) == 0) return;
        picked[SLOWER_FAR] = n;
    }
}

/* the first slot of the ghost list */
static PakEntrySlot *ghost_list_head(void) { return (PakEntrySlot *)ghost_refs_b.first; }
/* the last slot of the ghost list */
static PakEntrySlot *ghost_list_tail(void) { return (PakEntrySlot *)ghost_refs_b.last; }

void fe_car_ghosts(void)
{
    PakEntrySlot *picked[PICKED_COUNT];
    ProfileSlot *profile = players[0].handle_48->object;
    PakEntrySlot *best = NULL;
    PakEntrySlot *n;
    PakEntrySlot *next;
    PakEntrySlot *limit;
    s32 i;

    for (i = 0; i < GHOST_SLOTS; i++)
        ghost_binds[i].slot = NULL;
    for (i = 0; i < PICKED_COUNT; i++)
        picked[i] = NULL;
    for (i = 1; i < 4; i++)
        car_select_shown_car[i] = (s16)0xFFFF;
    if (game_mode != 2)
        return;
    if (old_track_flag == 0) {
        for (n = ghost_list_head(); n != NULL; n = next) {
            const PakEntry *d = ghost_entry(n);

            next = d->next;
            if (!here(d) || !mine(d, profile)) continue;
            if (best != NULL && !(d->score < slot_time(best))) continue;
            if (pp_ghost_slot_bind_back_select(n) != 0) best = n;
        }
        for (i = 0; i != 3; i++) {
            PakEntrySlot *slot = &sbase[i];
            const PakEntry *d = ghost_entry(slot);

            if (d->image == NULL || !here(d) || !mine(d, profile)) continue;
            if (best != NULL && !(d->score < slot_time(best))) continue;
            if (pp_ghost_slot_bind_back_select(slot) != 0) best = slot;
        }
        if (best == NULL) {
            for (n = ghost_list_head(); n != NULL; n = next) {
                const PakEntry *d = ghost_entry(n);

                next = d->next;
                if (here(d)) insert_fastest_first(n, d);
            }
            limit = sbase + 3;
            for (n = sbase; n < limit; n++) {
                const PakEntry *d = ghost_entry(n);

                if (d->image == NULL || !here(d)) continue;
                insert_fastest_first(n, d);
                limit = sbase + 3;
            }
            for (i = 1; i < 3; i++) {
                PakEntrySlot *v;

                if (ghost_binds[i].slot != NULL) continue;
                v = ghost_binds[i + 1].slot;
                if (v == NULL) continue;
                ghost_binds[i].slot = v;
                ghost_binds[i + 1].slot = NULL;
                i = 0;
            }
        } else {
            s32 shown = 1;

            picked[BEST] = best;
            for (n = ghost_list_head(); n != NULL; n = next) {
                const PakEntry *d = ghost_entry(n);

                next = d->next;
                if (!here(d) || n == best) continue;
                neighbour(picked, n, d, best);
            }
            limit = sbase + 3;
            for (n = sbase; n < limit; n++) {
                const PakEntry *d = ghost_entry(n);

                if (d->image == NULL || !here(d) || n == best) continue;
                neighbour(picked, n, d, best);
                limit = sbase + 3;
            }
            if (picked[FASTER_FAR] != NULL) {
                ghost_binds[1].slot = picked[FASTER_FAR];
                shown = 2;
            }
            for (i = FASTER_NEAR; i < PICKED_COUNT; i++) {
                PakEntrySlot *slot = picked[i];

                if (slot == NULL || shown >= 4) continue;
                ghost_binds[shown].slot = slot;
                shown++;
            }
        }
    } else {
        for (n = ghost_list_head(); n != NULL; n = next) {
            const PakEntry *d = ghost_entry(n);

            next = d->next;
            if (here(d)) insert_slowest_last(n, d);
        }
        limit = sbase + 3;
        for (n = sbase; n < limit; n++) {
            const PakEntry *d = ghost_entry(n);

            if (d->image == NULL || !here(d)) continue;
            insert_slowest_last(n, d);
            limit = sbase + 3;
        }
    }
    if (EXPANSION_PAK != 0)
        return;
    for (i = 2; i < 4; i++) {
        PakEntrySlot *slot = ghost_binds[i].slot;

        if (slot == NULL) continue;
        pp_ghost_entry_images_release(slot);
        ghost_binds[i].slot = NULL;
    }
}

/* ---- 0x8039D300 ---------------------------------------------------------- */
void fe_car_stat_factors(s32 p)
{
    s32 car = NAT_AT(car_select_selected, p);
    s32 offset = 13 * p + car;
    const CarSelectFactors *colour = &NAT_AT(factor_colour, NAT_AT(car_colour.choice, offset));
    const CarSelectFactors *trans = &NAT_AT(factor_trans, NAT_AT(car_trans.choice, offset));
    const CarSelectFactors *engine = &NAT_AT(factor_engine, NAT_AT(car_engine.choice, offset));
    const CarSelectFactors *tire = &NAT_AT(factor_tire, NAT_AT(car_tire.choice, offset));
    const CarSelectFactors *frame = &NAT_AT(factor_frame, NAT_AT(car_frame.choice, offset));
    CarSelectFactors *out = &car_select_stats[p];
    s32 i;

    for (i = 0; i < 4; i++) {
        f32 product = colour->v[i] * trans->v[i];

        out->v[i] = product * engine->v[i];
        out->v[i] = out->v[i] * tire->v[i];
        out->v[i] = out->v[i] * frame->v[i];
    }
}

/* ---- 0x8039D494 ---------------------------------------------------------- */
s32 fe_car_row_ok(s32 k, s32 p)
{
    s32 ok = 1;
    s32 car = car_select_selected[p];

    if ((k == 13 || k == 14) && CHEAT_TIRE_SCALING == 0) ok = 0;
    if (EXPANSION_PAK == 0) {
        if (k == 11) {
            s32 venue = track_index;

            if (venue >= 0 && venue < 6) ok = 0;
        }
        if (k == 0x11 || k == 0x12) ok = 0;
    }
    if (car_select_ghost_rows == 0) {
        if (k == 0x10) ok = 0;
        else if (k == 0x11 || k == 0x12) ok = 0;
    }
    if (k == 6) {
        s32 mode = game_mode;

        if (mode == 2 || mode == 6) ok = 0;
    }
    if ((k == 7 || k == 8 || k == 9) && game_mode == 6 && cheats.battle_paint_shop_value == 0) ok = 0;
    if (k == 7 && !(NAT_AT(car_select_option_mask, car) & 1)) ok = 0;
    if (k == 8 && !(NAT_AT(car_select_option_mask, car) & 2)) ok = 0;
    if (k == 9 && !(NAT_AT(car_select_option_mask, car) & 4)) ok = 0;
    if (k == 10 && game_mode != 6) ok = 0;
    if ((k == 0x10 || k == 0x11 || k == 0x12) && game_mode != 2) ok = 0;
    if (k == 12 || k == 15) ok = 0;
    return ok;
}

/* ---- 0x8039E3BC (player in t4) -------------------------------------------- */
void fe_car_rows_build(s32 p)
{
    s32 k;

    NAT_AT(car_select_row_count, p) = 0;
    for (k = 0; k != 0x13; k++) {
        s32 n;

        if (fe_car_row_ok(k, p) == 0) continue;
        n = car_select_row_count[p];
        NAT_AT(car_select_row_kinds[p].kind, n) = (u32)k;
        car_select_row_count[p] = n + 1;
    }
}

/* ---- 0x8039FF04 ---------------------------------------------------------- */
/* the scene node of an element gets the named texture */
static void element_texture_set(const CarSelectElement *e, const char *name)
{
    s16 found;
    void *texture = pp_MBOX_FindTexture_Err(name, &found, 0, language_index(), 1);

    pp_scene_node_tex_set((s16)e->node, texture_address(texture), -1);
}
/* the element's position divided by the split-screen scale, z from the argument */
static void position_scale(CarSelectElement *e, f32 z)
{
    f32 f0 = 1.0f / car_select_split_scale;
    f32 x = e->pos[0] * f0;
    f32 y = e->pos[1] * f0;
    f32 scaled_z = z * f0;

    e->pos[0] = x;
    e->pos[1] = y;
    e->pos[2] = scaled_z;
}

void fe_car_rows_setup(s32 player)
{
    u32 color = car_select_row_color;
    CarSelectScreen *screen;
    CarSelectElement *banner;
    CarSelectElement *turntable;
    CarSelectElement *ready_a;
    CarSelectElement *ready_b;
    CarSelectElement *all_a;
    CarSelectElement *all_b;
    CarSelectElement *e;
    s32 p;
    s32 k;
    f32 tilt;
    f32 f24;
    f32 f26;
    const f32 f20 = 100.0f;

    if (nplayers == 1) car_select_split_scale = 1.0f;
    p = (s8)player;
    screen = &NAT_AT(car_select_screens, p);
    for (k = 0; k < 44; k++) {
        u32 kind;
        u32 flags;
        s32 h;
        s32 str;

        e = k < ROW_COUNT ? &screen->rows[k] : k < 2 * ROW_COUNT ? &screen->echoes[k - ROW_COUNT] : &screen->titles[k - 2 * ROW_COUNT];
        if (e->node != -1) continue;
        memcpy(e->matrix, identity_matrix, sizeof identity_matrix);
        kind = e->kind;
        str = pp_res_record_find_by_name((const u8 *)nat_map_host(NAT_AT(car_select_row_names, kind)), 0, language_index(), 1);
        flags = (kind == 0 || kind == 1 || kind == 2) ? 0x42000u : 0;
        h = pp_sign_extend_call((u32)str, nat_map_n64(e->matrix), -1, flags);
        e->node = h;
        scene_node_color_set((s16)h, &color);
        scene_node_hide(e->node, 1, VIEWS_ALL);
        scene_node_show(e->node, 0, 1u << ((u32)player & 31));
    }
    banner = &screen->titles[TITLE_BANNER];
    turntable = &screen->titles[TITLE_TURNTABLE];
    ready_a = &screen->titles[TITLE_READY_A];
    ready_b = &screen->titles[TITLE_READY_B];
    all_a = &screen->titles[TITLE_ALL_READY_A];
    all_b = &screen->titles[TITLE_ALL_READY_B];

    element_texture_set(banner, TEXTURE_BANNER);
    memcpy(banner->matrix, identity_matrix, sizeof identity_matrix);
    tilt = TITLE_TILT;
    mat3_tilt_x(tilt, mat3_of(banner->matrix));
    banner->pos[0] = 0.0f;
    banner->pos[1] = nplayers >= 2 ? 105.0f : 115.0f;
    {
        f32 f0 = 1.0f / car_select_split_scale;
        f32 x = banner->pos[0] * f0;
        f32 y = banner->pos[1] * f0;

        banner->pos[0] = x;
        banner->pos[1] = y;
        banner->pos[2] = 200.0f * f0;
    }
    if (game_mode == 2) scene_node_show(banner->node, 0, VIEWS_ALL);
    element_texture_set(turntable, TEXTURE_TURNTABLE);
    element_texture_set(ready_a, TEXTURE_READY_A);
    memcpy(ready_a->matrix, identity_matrix, sizeof identity_matrix);
    mat3_tilt_x(tilt, mat3_of(ready_a->matrix));
    ready_a->pos[0] = car_select_title_layout[1];
    if (nplayers >= 2) {
        f24 = car_select_title_layout[2];
        ready_a->pos[1] = f24;
        f26 = car_select_title_layout[3];
    } else {
        f26 = car_select_title_layout[4];
        ready_a->pos[1] = f26;
        f24 = car_select_title_layout[5];
    }
    ready_a->pos[2] = f20;
    mat3_scale(mat3_const_of(ready_a->matrix), mat3_of(ready_a->matrix), 0.5f);
    memcpy(ready_b->matrix, identity_matrix, sizeof identity_matrix);
    mat3_tilt_x(tilt, mat3_of(ready_b->matrix));
    mat3_turn_z(car_select_title_layout[6], mat3_of(ready_b->matrix));
    ready_b->pos[0] = car_select_title_layout[7];
    ready_b->pos[1] = nplayers >= 2 ? f24 : f26;
    ready_b->pos[2] = f20;
    element_texture_set(all_a, TEXTURE_ALL_READY);
    memcpy(all_a->matrix, identity_matrix, sizeof identity_matrix);
    mat3_tilt_x(tilt, mat3_of(all_a->matrix));
    all_a->pos[0] = car_select_title_layout[8];
    all_a->pos[1] = nplayers < 2 ? f26 : f24;
    position_scale(all_a, f20);
    mat3_scale(mat3_const_of(all_a->matrix), mat3_of(all_a->matrix), 0.5f);
    memcpy(all_b->matrix, identity_matrix, sizeof identity_matrix);
    mat3_tilt_x(tilt, mat3_of(all_b->matrix));
    all_b->pos[0] = car_select_title_layout[9];
    all_b->pos[1] = nplayers < 2 ? f26 : f24;
    position_scale(all_b, f20);
    car_select_rows_built[p] = 1;
    car_select_rows_snap[p] = 1;
    pp_view_records_reset_all();
}

/* ---- 0x8039E200 (s1 = cursor, s2 = step; returns the new cursor) ---------- */
PakEntrySlot *fe_car_ghost_next(PakEntrySlot *cursor, s32 d)
{
    s32 step = (s8)d;
    PakEntrySlot *s1 = cursor;
    PakEntrySlot *s0;

    if (s1 == NULL) {
        if (step > 0) s1 = ghost_list_head();
        else s1 = sbase + 2;
    }
    while (s1 != NULL) {
        const PakEntry *entry = ghost_entry(s1);
        s32 venue = track_index;

        if (step > 0) {
            s0 = entry->next;
        } else {
            PakEntrySlot *head = ghost_list_head();

            if (s1 == head) {
                s0 = NULL;
            } else {
                s0 = head;
                while (s0 != NULL) {
                    PakEntrySlot *following = ghost_entry(s0)->next;

                    if (s1 == following) break;
                    s0 = following;
                }
            }
        }
        if (venue == entry->track && hhigh == entry->hhigh
            && s1 != ghost_binds[1].slot && s1 != ghost_binds[2].slot && s1 != ghost_binds[3].slot) {
            GhostDataHandle *samples;

            if (entry->note == NULL) {
                samples = entry->samples;
            } else if (pp_ghost_slot_bind_back_select(s1) == 0) {
                goto next;
            } else {
                samples = ghost_entry(s1)->samples;
            }
            if (samples != NULL) return s1;
        }
    next:
        if (s0 == NULL) {
            PakEntrySlot *saved = sbase;

            if (s1 == saved) s0 = step > 0 ? saved + 1 : ghost_list_tail();
            else if (s1 == saved + 1) s0 = step > 0 ? saved + 2 : saved;
            else if (s1 == saved + 2) { if (step < 0) s0 = saved + 1; }
            else if (step > 0) s0 = saved;
        }
        s1 = s0;
    }
    return s1;
}

/* 0x8039156C fe_car_slots_reset: native, game/frontend/fe_car_slots_reset.c */

/* ---- 0x80391470 ---------------------------------------------------------- */
static void model_reset(CarSelectModel *m)
{
    m->shown = 0;
    m->hide_pending = 1;
    m->tire_set = 0;
    m->sound = -1;
    m->ready = 0;
    m->colour[0] = 0xFF;
    m->colour[1] = 0xFF;
    m->colour[2] = 0xFF;
    m->tire = -1;
    m->option_a = -1.0f;
    m->option_b = -1.0f;
}
void fe_car_models_reset(void)
{
    s32 i;

    for (i = 0; i < 52; i++)
        model_reset(&car_select_models[i]);
    /* the model slots the screen shares with the car model table: the 52 bytes from 0x8013FE90 (the eight of arr_8013FE90, the slots 0 and 1) */
    for (i = 0; i < 8; i++)
        arr_8013FE90[i] = 0;
    car_model_slots[0].flag = 0;
    car_model_slots[0].flag1 = 0;
    car_model_slots[0].active = 0;
    car_model_slots[0].marker = 0;
    car_model_slots[0].value = 0;
    car_model_slots[0].data = NULL;
    car_model_slots[1].flag = 0;
    car_model_slots[1].flag1 = 0;
    car_model_slots[1].active = 0;
    car_model_slots[1].marker = 0;
    car_model_slots[1].value = 0;
}

/* ---- 0x8039D6A4 (player in fp) ------------------------------------------- */
/* the alpha of a row record from its scroll position y (window f14 .. f0, fade width f2) */
static u8 fade(f32 y, f32 f14, f32 f0, f32 f2)
{
    if (f14 < y) return pp_f2i_u8(255.0f - (y - f14) * 255.0f / f2);
    if (y < f0) return pp_f2i_u8(255.0f - (f0 - y) * 255.0f / f2);
    return 0xFF;
}
void fe_car_rows_update(s32 player)
{
    s32 p = (s8)player;
    CarSelectScreen *screen;
    CarSelectElement *turntable;
    u32 tint;
    s32 settled = 1;
    f32 prev[3];
    f32 f20;
    f32 f18;
    f32 f24;
    f32 f30;
    f32 f26;
    const f32 f28 = 0.0f;
    s32 cursor;
    s32 k;
    f32 *step;

    tint = car_select_fade_color;
    if (NAT_AT(car_select_rows_built, p) == 0) return;
    {
        f32 f14 = ROW_WINDOW_TOP;
        f32 f2 = (f32)(car_select_row_count[p] - 1);
        f32 f4 = ROW_WINDOW_BOTTOM;
        f32 f12 = ROW_PITCH;
        f32 f0;

        f18 = ROW_CAMERA_SCALE;
        f0 = f14 - f4;
        cursor = car_select_cursor[p];
        if (f0 < f2 * f12 * f18) f20 = f14 - (f32)cursor * f0 / f2;
        else f20 = f14 - (f32)cursor * f12 * f18;
    }
    screen = &car_select_screens[p];
    turntable = &screen->titles[TITLE_TURNTABLE];
    memcpy(prev, turntable->pos, sizeof prev);
    {
        f32 f2 = TURNTABLE_PERIOD;
        f32 f0;

        turntable->level = turntable->level + f2 * tick_dt;
        f0 = turntable->level;
        if (f2 < f0) turntable->level = f0 - f2;
    }
    {
        f32 f0 = ROW_PLANE_DEPTH;
        f32 f2 = ROW_FOCAL;
        f32 f4 = ROW_X;
        f32 f8;
        f32 g4;
        f32 f6;

        f18 = ROW_CAMERA_SCALE;
        f8 = f4 * f0;
        g4 = -170.0f * f18;
        f6 = f20 * f0;
        turntable->pos[2] = f0;
        turntable->pos[0] = f8 / f2 + g4;
        turntable->pos[1] = f6 / f2;
    }
    if (car_select_rows_snap[p] == 0) {
        /* the camera height eases towards its target */
        f32 f22 = prev[1];
        f32 f16 = turntable->pos[1];
        f32 f12 = fabsf(f16 - f22);
        f32 *camera_step = &car_select_ease_step[p];
        f32 f2 = *camera_step;

        if (f2 < f12 * 60.0f * f18 / 10.0f) {
            f32 g2 = f12 * 60.0f * f18 / 10.0f;
            f32 f14 = 540.0f * f18;
            f32 f0 = 180.0f * f18;

            *camera_step = g2;
            if (!(g2 < f14)) *camera_step = f14;
            f2 = *camera_step;
            if (f0 < f2) *camera_step = f2;
            else *camera_step = f0;
            f2 = *camera_step;
        }
        if (f2 * tick_dt + f22 < f16) turntable->pos[1] = f2 * tick_dt + f22;
        else if (f16 < f22 - f2 * tick_dt) turntable->pos[1] = f22 - f2 * tick_dt;
        else *camera_step = 180.0f * f18;
    }
    mat3_scale(mat3_const_of(identity_matrix), mat3_of(turntable->matrix), f18 * TURNTABLE_SCALE);
    mat3_turn_z(turntable->level, mat3_of(turntable->matrix));
    f30 = HIGHLIGHT_BASE;
    mat3_tilt_x(f30, mat3_of(turntable->matrix));
    f24 = (f32)car_select_cursor[p] * ROW_PITCH * ROW_CAMERA_SCALE + f20;
    f26 = HIGHLIGHT_MAX;
    step = &car_select_ease_step[4 + p];
    for (k = 0; k != ROW_COUNT; k++) {
        CarSelectElement *row = &screen->rows[k];
        CarSelectElement *echo = &screen->echoes[k];
        u32 kind = car_select_row_kinds[p].kind[car_select_cursor[p]];
        f32 f0 = row->level;
        s16 found;
        void *texture;

        /* the row's highlight rises towards the top level on the cursor's row kind, falls to 0 elsewhere */
        if ((u32)k == kind) {
            if (f0 < f26) {
                row->level = f0 + HIGHLIGHT_RISE * tick_dt;
                f0 = row->level;
            }
            if (f26 < f0) row->level = f26;
            if (car_select_rows_snap[p] != 0) row->level = f26;
        } else {
            if (f28 < f0) {
                row->level = f0 - HIGHLIGHT_FALL * tick_dt;
                f0 = row->level;
            }
            if (f0 < f28) row->level = f28;
            if (car_select_rows_snap[p] != 0) row->level = f28;
        }
        memcpy(prev, row->pos, sizeof prev);
        f20 = ROW_X;
        f18 = ROW_CAMERA_SCALE;
        row->pos[1] = f24;
        row->pos[0] = -120.0f * f18 + f20;
        row->pos[2] = ROW_FOCAL;
        if (car_select_rows_snap[p] == 0) {
            /* the row's y eases towards its slot */
            f32 f22 = prev[1];
            f32 f12 = row->pos[1];
            f32 f16 = fabsf(f12 - f22);
            f32 f2 = *step;

            if (f2 < f16 * 60.0f / 10.0f) {
                f32 f14 = 540.0f * f18;
                f32 g2 = f16 * 60.0f / 10.0f;
                f32 g0 = 180.0f * f18;

                *step = g2;
                if (!(g2 < f14)) *step = f14;
                f2 = *step;
                if (g0 < f2) *step = f2;
                else *step = g0;
                f2 = *step;
            }
            if (f2 * tick_dt + f22 < f12) {
                settled = 0;
                row->pos[1] = f2 * tick_dt + f22;
            } else if (f12 < f22 - f2 * tick_dt) {
                settled = 0;
                row->pos[1] = f22 - f2 * tick_dt;
            }
        }
        {
            f32 y = row->pos[1];
            f32 z = row->pos[2];

            echo->pos[1] = y;
            echo->pos[2] = z;
            echo->pos[0] = 120.0f * f18 + f20;
            echo->level = row->level;
        }
        mat3_scale(mat3_const_of(identity_matrix), mat3_of(row->matrix), f18);
        mat3_scale(mat3_const_of(identity_matrix), mat3_of(echo->matrix), ROW_CAMERA_SCALE);
        mat3_tilt_x(row->level - f30, mat3_of(row->matrix));
        mat3_tilt_x(echo->level - f30, mat3_of(echo->matrix));
        if (f30 < row->level)
            texture = pp_MBOX_FindTexture_Err(TEXTURE_ROW_ON, &found, 0, language_index(), 1);
        else
            texture = pp_MBOX_FindTexture_Err(TEXTURE_ROW_OFF, &found, 0, language_index(), 1);
        pp_scene_node_tex_set((s16)row->node, texture_address(texture), -1);
        pp_scene_node_tex_set((s16)echo->node, texture_address(texture), -1);
        {
            /* the row's alpha: 0 outside the window, faded over one row at its edges */
            f32 f14 = ROW_WINDOW_TOP;
            f32 f2 = ROW_PITCH * ROW_CAMERA_SCALE;
            f32 y = row->pos[1];

            if (f14 + f2 < y) {
                row->alpha = 0;
            } else {
                f32 g0 = ROW_WINDOW_BOTTOM;

                if (y < g0 - f2) row->alpha = 0;
                else row->alpha = fade(y, f14, g0, f2);
            }
        }
        if (fe_car_row_ok(k, p) == 0) row->alpha = 0;
        tint = (tint & ~0xFFu) | row->alpha;
        echo->alpha = row->alpha;
        scene_node_color_set((s16)row->node, &tint);
        scene_node_color_set((s16)echo->node, &tint);
        if (fe_car_row_ok(k, p) == 0) {
            scene_node_hide(row->node, 1, VIEWS_ALL);
            scene_node_hide(echo->node, 1, VIEWS_ALL);
            continue;
        }
        if (row->alpha == 0 || car_select_confirmed[p] == 1) {
            scene_node_hide(row->node, 1, VIEWS_ALL);
            scene_node_hide(echo->node, 1, VIEWS_ALL);
        } else {
            u32 view = 1u << ((u32)p & 31);

            scene_node_show(row->node, 0, view);
            scene_node_show(echo->node, 0, view);
        }
        f24 = f24 - ROW_PITCH * ROW_CAMERA_SCALE;
    }
    if (car_select_confirmed[p] == 1) {
        scene_node_hide(screen->titles[TITLE_READY_A].node, 1, VIEWS_ALL);
        scene_node_hide(screen->titles[TITLE_READY_B].node, 1, VIEWS_ALL);
        turntable->pos[2] = 2000.0f;
    } else {
        u32 view = 1u << ((u32)p & 31);

        scene_node_show(screen->titles[TITLE_READY_A].node, 0, view);
        scene_node_show(screen->titles[TITLE_READY_B].node, 0, view);
    }
    if (car_select_all_confirmed == 1) {
        scene_node_hide(screen->titles[TITLE_ALL_READY_A].node, 1, VIEWS_ALL);
        scene_node_hide(screen->titles[TITLE_ALL_READY_B].node, 1, VIEWS_ALL);
    } else {
        u32 view = 1u << ((u32)p & 31);

        scene_node_show(screen->titles[TITLE_ALL_READY_A].node, 0, view);
        scene_node_show(screen->titles[TITLE_ALL_READY_B].node, 0, view);
    }
    if (settled == 1) *step = f28;
    car_select_rows_snap[p] = 0;
}

/* ---- dispatch entries (image A) ------------------------------------------- */
#define RET0 PPRet r; memset(&r, 0, sizeof r)
static PPRet t_leave(const PPArg *a) { RET0; (void)a; fe_car_leave(); return r; }
static PPRet t_0498(const PPArg *a) { RET0; (void)a; fe_car_ghosts(); return r; }
static PPRet t_d300(const PPArg *a) { RET0; fe_car_stat_factors((s32)a[0].v.i); return r; }
static PPRet t_d494(const PPArg *a) { RET0; r.i = (u32)fe_car_row_ok((s32)a[0].v.i, (s32)a[1].v.i); return r; }
static PPRet t_e3bc(const PPArg *a) { RET0; fe_car_rows_build((s32)a[0].v.i); return r; }
/* the player is the byte of the caller's frame word at its stack pointer (the original's frame is 0x50 bytes) */
static PPRet t_ff04(const PPArg *a) { RET0; (void)a; fe_car_rows_setup((s8)(nat_peek_u32(NAT_FRAME_ADDR(0x50, 0x50)) & 0xFFu)); return r; }
static PPRet t_e200(const PPArg *a)
{
    RET0;
    PakEntrySlot *next = fe_car_ghost_next(a[0].v.i != 0 ? ghost_slot_arg(a[0].v.i) : NULL, (s32)a[1].v.i);

    r.i = next != NULL ? nat_map_n64(next) : 0;
    return r;
}
static PPRet t_1470(const PPArg *a) { RET0; (void)a; fe_car_models_reset(); return r; }
static PPRet t_d6a4(const PPArg *a) { RET0; fe_car_rows_update((s32)a[0].v.i); return r; }
static const PPPortInfo e_leave = { "fe_car_leave", 0x8039D05Cu, "", 'v', 32, t_leave, 'A' };
static const PPPortInfo e_0498 = { "fe_car_ghosts", 0x803A0498u, "", 'v', 32, t_0498, 'A' };
static const PPPortInfo e_d300 = { "fe_car_stat_factors", 0x8039D300u, "i", 'v', 32, t_d300, 'A' };
static const PPPortInfo e_d494 = { "fe_car_row_ok", 0x8039D494u, "ii", 'i', 32, t_d494, 'A' };
static const PPPortInfo e_e3bc = { "fe_car_rows_build", 0x8039E3BCu, "i", 'v', 32, t_e3bc, 'A' };
static const PPPortInfo e_ff04 = { "fe_car_rows_setup", 0x8039FF04u, "", 'v', 32, t_ff04, 'A' };
static const PPPortInfo e_e200 = { "fe_car_ghost_next", 0x8039E200u, "ii", 'i', 32, t_e200, 'A' };
extern const PPPortInfo pp_info_fe_car_slots_reset;   /* game/frontend/fe_car_slots_reset.c: native */
static const PPPortInfo e_1470 = { "fe_car_models_reset", 0x80391470u, "", 'v', 32, t_1470, 'A' };
static const PPPortInfo e_d6a4 = { "fe_car_rows_update", 0x8039D6A4u, "i", 'v', 32, t_d6a4, 'A' };
const PPPortInfo *const fe10_carfns1_entries[] = { &e_leave, &e_0498, &e_d300, &e_d494, &e_e3bc, &e_ff04, &e_e200,
                                                   &pp_info_fe_car_slots_reset, &e_1470, &e_d6a4, NULL };

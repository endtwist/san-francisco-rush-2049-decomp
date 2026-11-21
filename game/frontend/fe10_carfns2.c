/*
 * fe10_carfns2 — per-frame update of the car-select screen and its car model helpers.
 *
 * fe_car_frame is the screen's per-frame function. It animates the shown cars (spin, follow speed, colour tint, wheels), updates the stat bars, and allocates and releases the car sounds. The helpers:
 * fe_car_model places and shows a car model, fe_car_snd_alloc and fe_car_snd_release start and stop the car sound, fe_car_tint sets the car colour from the player's colour bytes, fe_car_stats updates the
 * stat values from the option tables, fe_car_wheels positions the wheels.
 *
 * Native: the screen's records are the typed globals of native/types.h (car_select_entries, car_select_models, car_sound_records, car_stat_bars, the option tables car_trans / car_engine / car_tire /
 * car_frame / car_colour with their per-player rows `current`, wheel_scale_front / _rear, car_tex_index, car_part_slots, models); the vectors and matrices the original kept in its frame are locals. A car id,
 * a player or a slot outside its table is a fault (NAT_AT). The ROM's string constants stay in the ROM data the model carries (car_stat_title_name, car_stat_format); the format strings are reached
 * through nat_ptr. The callees that are converted are called directly; the others (res_request, scene_node_create_for_views, sign_extend_call) stay registry calls.
 *
 * ROM: 0x8039EF08 (4092 bytes)  fe_car_frame
 * ROM: 0x80390DCC (1700 bytes)  fe_car_model
 * ROM: 0x80390BC0 (364 bytes)  fe_car_snd_alloc
 * ROM: 0x8039ED20 (480 bytes)  fe_car_tint
 * ROM: 0x8039E444 (2268 bytes)  fe_car_stats
 * ROM: 0x80390D2C (160 bytes)  fe_car_snd_release
 * ROM: 0x80390A28 (400 bytes)  fe_car_wheels
 */
#include "runtime/pp_rt.h"
#include <string.h>
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "native/nat_idx.h"
#include "native/nat_buf.h"
#include "native/nat_host.h"
#include "native/nat_thunk.h"
#include "render/scene_native.h"
#include "rom_calls.h"
/* rom_calls.h: the registry calls of the callees that are converted; they are called directly here */
#undef scene_node_hide
#undef scene_node_show
#undef scene_node_release
#undef scene_node_release_one
#undef scene_node_pose_set
#undef scene_node_tex_set
#undef scene_node_color_set
#undef scene_node_reparent
#undef scene_node_fields_1a_1c_set
#undef car_parts_color_set
#undef player_state_get
#undef car_model_ids_lookup
#undef car_model_build
#undef car_part_texture_set
#undef car_paint_palette_build
#undef car_model_slot_init
#undef res_record_find_by_name
#undef text_scale_get
#undef mat3_scale
#undef mat3_copy
#undef mat3_rotate_x
#undef mat3_rotate_y
#undef mat3_rotate_z
#undef mat3_mul_vec3
#undef res_slot_release
#undef stat_race_end

void scene_node_hide(s32 node, s32 mode, u32 views);
void scene_node_show(s32 node, s32 mode, u32 views);
void scene_node_release(s16 node, s32 free_children);
void scene_node_release_one(s16 index);
void scene_node_pose_set(s16 node, const f32 *pos, const f32 *mat);
void pp_scene_node_tex_set(s16 node_index, s32 value, s32 word);
void scene_node_color_set(s16 index, const u32 *color);
void scene_node_reparent(s16 node, s16 parent);
void scene_node_fields_1a_1c_set(s32 index, s32 halfword, u32 word);
void car_parts_color_set(s16 idx, const u32 *color);
s8 player_state_get(s32 index);
void pp_car_model_ids_lookup(s16 slot, s16 car, s8 model);
void pp_car_model_build(s16 index, s16 palette, s32 mode);
void pp_car_part_texture_set(s16 part, s16 car, s16 tex);
void pp_car_paint_palette_build(s16 index, s16 palette, u8 first, u8 second, u8 third);
void car_model_slot_init(s32 index, s32 kind, CarModelBuf *data);
s32 pp_res_record_find_by_name(const u8 *name, s8 first, s8 last, s8 complain);
f32 pp_text_scale_get(void);
void mat3_scale(const f32 (*src)[3], f32 (*dst)[3], f32 scale);
void mat3_copy(const f32 *src, f32 *dst);
void mat3_rotate_x(f32 angle, f32 (*uv)[3]);
void mat3_rotate_y(f32 angle, f32 (*uv)[3]);
void mat3_rotate_z(f32 angle, f32 (*uv)[3]);
void mat3_mul_vec3(const f32 *vec, f32 *out, const f32 *mat);
void res_slot_release(s32 i);
void stat_race_end(s32 index);

void fe_car_wheels(s16 car, s16 slot);
s32 fe_car_snd_alloc(s16 car, s16 model, u32 *sound_out);
void fe_car_model(s16 car, s16 slot, u8 red, u8 green, u8 blue, s16 part_texture, const f32 *pos, const f32 *mat, u8 alpha);
void fe_car_tint(s32 flag);
void fe_car_stats(s32 player);
void fe_car_frame(void);
void fe_car_snd_release(s32 car);

/* the ROM's 3x3 identity (0x8011418C) */
static const f32 identity[9] = { 1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f };
#define IDENTITY ((const f32 (*)[3])identity)

#define CARS_PER_PLAYER 13
#define MATRIX(m) ((f32 (*)[3])(m))
/* the layer mask value 15 selects every view */
#define ALL_VIEWS 0xFu

/* the N64 address word of a native object for a callee that still takes one (0: none) */
static s32 addr_of(const void *p) { return p != NULL ? (s32)nat_map_n64(p) : 0; }

/* the setup bytes of a ghost header the car select reads for the extra slots of mode 2 (the header's byte run at +8) */
#define GHOST_CAR(h) ((h)->raw_8[0])
#define GHOST_TIRE(h) ((s8)(h)->raw_8[4])
#define GHOST_PAINT_R(h) ((h)->raw_8[7])
#define GHOST_PAINT_G(h) ((h)->raw_8[8])
#define GHOST_PAINT_B(h) ((s8)(h)->raw_8[9])
#define GHOST_TYRE(h) ((s8)(h)->raw_8[10])
#define GHOST_WHEEL_FRONT(h) ((s8)(h)->raw_8[12])
#define GHOST_WHEEL_REAR(h) ((s8)(h)->raw_8[13])

/* the header of the ghost bound to an extra slot, NULL when the slot has none */
static const GhostHeader *slot_ghost(s32 k)
{
    const PakEntrySlot *slot = NAT_AT(ghost_binds, k).slot;

    return slot != NULL ? slot->entry->image->header : NULL;
}

/* ---- 0x80390A28: the four wheels of car id `car` ------------------------
 * For wheel i 0..3 the part node (the low half of details[i] of the car's part slot) gets its position from the car's wheel table
 * (x, y + 1.25, z) and its scale from the option table (wheels 0, 1: front, 2, 3: rear) at the player's row `slot`; a scale of exactly
 * 1.0 copies the identity, else the identity scaled. */
void fe_car_wheels(s16 car, s16 slot)
{
    s32 model = car % CARS_PER_PLAYER;
    const CarSpec *spec = car_spec_table[NAT_IDX(model, CARS_PER_PLAYER)].spec;
    s32 i;

    for (i = 0; i < 4; i++) {
        s16 node = (s16)NAT_AT(car_part_slots, car).details_1C_[i];
        s32 row = CARS_PER_PLAYER * (1 + slot) + model;
        f32 scale;

        *scene_node_obj_f32(node, 36) = spec->tire_pos_x[i];
        *scene_node_obj_f32(node, 40) = spec->tire_pos_y[i] + 1.25f;
        *scene_node_obj_f32(node, 44) = spec->tire_positions[i];
        scale = i < 2 ? NAT_AT(wheel_scale_front, row) : NAT_AT(wheel_scale_rear, row);
        if (scale == 1.0f)
            mat3_copy(identity, scene_node_obj_f32(node, 0));
        else
            mat3_scale(IDENTITY, MATRIX(scene_node_obj_f32(node, 0)), scale);
    }
}

/* ---- 0x80390BC0: the sound record of car id `car` -----------------------
 * One of this car in use: *sound_out = its handle, return 1. Else the first record of this car, else the first free one (car < 0; none: return 0)
 * gets the car; then res_request (0x58 + model, 1, 1, 0, 0) -> the handle, stored in the record and *sound_out; the record is in use;
 * car_model_slot[car] = handle; car_model_slot_init (car, model, 0); return 1. */
s32 fe_car_snd_alloc(s16 car, s16 model, u32 *sound_out)
{
    CarSoundRecord *rec;
    s32 i;
    s32 handle;

    for (i = 0; i < 16; i++) {
        if (car == car_sound_records[i].car && car_sound_records[i].in_use != 0) {
            *sound_out = car_sound_records[i].handle;
            return 1;
        }
    }
    for (i = 0; i != 16; i++) {
        if (car == car_sound_records[i].car)
            break;
    }
    if (i == 16) {
        for (i = 0; i != 16; i++) {
            if (car_sound_records[i].car < 0)
                break;
        }
        if (i == 16)
            return 0;
        car_sound_records[i].car = (s8)car;
    }
    rec = &car_sound_records[i];
    handle = res_request((u32)model + 0x58, 1, 1, 0, 0);
    rec->handle = (u32)handle;
    *sound_out = (u32)handle;
    rec->in_use = 1;
    NAT_AT(car_model_slot, car) = (s16)rec->handle;
    car_model_slot_init(car, model, NULL);
    return 1;
}

/* ---- 0x80390D2C: release the sound record of car id `car` ----------------
 * The first record of the car: wait until its resource is resident (a busy-wait in the ROM, time passing through interrupts: the host hook
 * hands hardware time on, as the gfx waits do), release it, stat_race_end (car), the record is free again (handle -1, car -1, not in use). */
extern void (*race_load_spin_hook)(void);
void fe_car_snd_release(s32 car_arg)
{
    s32 car = (s16)car_arg;
    s32 i;

    for (i = 0; i < 16; i++) {
        CarSoundRecord *rec = &car_sound_records[i];

        if (rec->car != car)
            continue;
        while (player_state_get((s32)rec->handle) == 0)
            if (race_load_spin_hook) race_load_spin_hook();
        res_slot_release((s32)rec->handle);
        stat_race_end(car);
        rec->handle = 0xFFFFFFFFu;
        rec->car = (s8)0xFF;
        rec->in_use = 0;
        return;
    }
}

/* ---- 0x80390DCC: one car model of the car select -------------------------
 * car id, player slot, colour (red, green, blue), part texture, position vector, matrix, alpha.
 * The layer mask of slot 0..3 is 1 / 2 / 4 / 8, with fewer than 3 views slot 2 counts as 0 and 3 as 1.
 * alpha 0 (hide): not hidden yet: mark it and hide the model. Else with a sound still playing and the model shown: release the sound, reset the
 *   record and the car's part slot.
 * alpha != 0 (show): no sound yet: allocate it. Else with the sound playing: ids lookup once; model not shown: build and show it, its wheels and part texture;
 *   hide pending: show it again. A changed colour builds the paint palette; the parts colour word carries the alpha; the pose is the given matrix (column 1 scaled by
 *   the frame scale table when the frame scale is set) and position; a changed tyre sets the wheel texture (the attract demo and venues 0..5 use the fixed one); changed wheel scales
 *   place the wheels again. Last the node's flags lose bits 0x10 and 0x20 and its lights word is cleared. */
void fe_car_model(s16 car, s16 slot_arg, u8 red, u8 green, u8 blue, s16 part_texture, const f32 *pos, const f32 *mat, u8 alpha)
{
    u32 parts_colour = car_part_colour;
    s32 slot = slot_arg;
    u32 mask = 0;
    CarSelectModel *cm;
    CarPartSlot *parts;
    s32 model;
    s32 tyre;
    f32 pose[9];

    if (nplayers < 3) {
        if (slot == 2) slot = 0;
        if (slot == 3) slot = 1;
    }
    switch (slot) {
    case 0: mask = 1; break;
    case 1: mask = 2; break;
    case 2: mask = 4; break;
    case 3: mask = 8; break;
    default: break;   /* the ROM leaves the mask as the frame holds it; slots are 0..3 */
    }
    cm = &NAT_AT(car_select_models, car);
    parts = &NAT_AT(car_part_slots, car);
    if (alpha == 0) {
        if (cm->hide_pending == 0) {
            cm->hide_pending = 1;
            scene_node_hide(parts->id_0[0], 0, mask);
            return;
        }
        if (cm->sound == 0xFFFFFFFFu)
            return;
        if (player_state_get((s32)cm->sound) == 0)
            return;
        if (cm->shown == 0)
            return;
        fe_car_snd_release(car);
        cm->shown = 0;
        cm->sound_ready = 0;
        cm->sound = 0xFFFFFFFFu;
        cm->sound_allocated = 0;
        cm->paint_r = 0xFF;
        cm->paint_g = 0xFF;
        cm->paint_b = 0xFF;
        cm->tyre = -1;
        cm->wheel_rear = -1.0f;
        cm->wheel_front = -1.0f;
        scene_node_release((s16)parts->id_0[0], 1);
        parts->id_0[0] = 0;
        parts->id_0[1] = 0;
        parts->id_0[2] = 0;
        parts->id_0[3] = 0;
        parts->body_10 = 0;
        parts->node = 0;
        parts->details_1C_[0] = 0;
        parts->details_1C_[1] = 0;
        parts->details_1C_[2] = 0;
        parts->details_1C_[3] = 0;
        return;
    }
    if (cm->sound_allocated == 0) {
        cm->sound_allocated = (u8)fe_car_snd_alloc(car, (s16)(car % CARS_PER_PLAYER), &cm->sound);
        return;
    }
    if (player_state_get((s32)cm->sound) == 0)
        return;
    if (cm->sound_ready == 0) {
        cm->sound_ready = 1;
        pp_car_model_ids_lookup(car, (s16)(car % CARS_PER_PLAYER), (s8)NAT_AT(car_model_slot, car));
    }
    model = (s16)(car % CARS_PER_PLAYER);
    if (cm->shown == 0) {
        cm->shown = 1;
        cm->hide_pending = 0;
        pp_car_model_build(car, (s16)mask, 0);
        scene_node_show(parts->id_0[0], 1, mask);
        scene_node_hide(parts->body_10, 1, mask);
        fe_car_wheels(car, slot);
        pp_car_part_texture_set((s16)model, (s16)slot, part_texture);
    }
    if (cm->hide_pending != 0) {
        scene_node_show(parts->id_0[0], 0, mask);
        cm->hide_pending = 0;
    }
    if (!((s32)red == (s8)cm->paint_r && (s32)green == (s8)cm->paint_g && (s32)blue == (s8)cm->paint_b)) {
        pp_car_paint_palette_build(car, (s16)model, red, green, blue);
        cm->paint_r = red;
        cm->paint_g = green;
        cm->paint_b = blue;
    }
    parts_colour = (parts_colour & 0xFFFFFF00u) | alpha;   /* the last byte of the colour word is the alpha */
    car_parts_color_set(car, &parts_colour);
    memcpy(pose, mat, sizeof pose);
    if (unk_801613AB != 0) {
        f32 scale = NAT_AT(arr_801106C0, unk_801613AB);

        pose[1] = pose[1] * scale;
        pose[4] = pose[4] * scale;
        pose[7] = pose[7] * scale;
    }
    scene_node_pose_set((s16)parts->id_0[0], pos, pose);
    tyre = NAT_AT(car_tex_index, CARS_PER_PLAYER * (1 + slot) + model);
    if (cm->tyre != tyre) {
        cm->tyre = tyre;
        if (unk_80156994 == 0 && track_index >= 0 && track_index < 6)
            pp_scene_node_tex_set((s16)parts->details_1C_[0], addr_of(NAT_AT(texdef_ref, 16).def), -1);
        else
            pp_scene_node_tex_set((s16)parts->details_1C_[0], addr_of(NAT_AT(texdef_ref, tyre + 3).def), -1);
    }
    if (unk_80156994 == 0) {
        if (track_index >= 0 && track_index < 6)
            pp_scene_node_tex_set((s16)parts->details_1C_[0], addr_of(NAT_AT(texdef_ref, 16).def), -1);
    }
    {
        s32 row = CARS_PER_PLAYER * (1 + slot) + model;
        f32 front = NAT_AT(wheel_scale_front, row);

        if (!(cm->wheel_front == front && cm->wheel_rear == NAT_AT(wheel_scale_rear, row))) {
            cm->wheel_front = front;
            cm->wheel_rear = NAT_AT(wheel_scale_rear, row);
            fe_car_wheels(car, slot);
        }
    }
    {
        ModelRec *node = &NAT_AT(models, (s32)parts->id_0[0]);
        u32 flags = node->flags;

        node->lights = 0;
        node->flags = flags & ~0x10u & ~0x20u;
    }
}

/* ---- 0x8039ED20: tint of player 1's car model ----------------------------
 * flag 1: the colour car_tint_colours[0], else [1]; when the car (car_select_car[0]) has a model: scene_node_color_set for the model and the parts
 * (body, node, the four wheels). */
void fe_car_tint(s32 flag)
{
    u32 colour = car_tint_colours[flag == 1 ? 0 : 1];
    const CarPartSlot *parts = &NAT_AT(car_part_slots, car_select_car[0]);
    s32 node_word = parts->id_0[0];
    s32 i;

    if (node_word == 0)
        return;
    scene_node_color_set((s16)node_word, &colour);
    scene_node_color_set((s16)parts->body_10, &colour);
    scene_node_color_set((s16)parts->node, &colour);
    for (i = 0; i < 4; i++)
        scene_node_color_set((s16)parts->details_1C_[i], &colour);
}

/* ---- 0x8039E444: the stat bars (one player) ------------------------------
 * Only with fewer than 2 players and not in game mode 2. Confirmed, or the cursor row's kind not 1..5: the 11 bars (node != -1) are hidden and
 * unparented. Else (the player's car part slot): no header yet: the header node is made from the title text, else its transform is the car's
 * body transform; the panel light's direction is the axis rotated into the car's frame; the bars i 0..10 (kind 0..4: engine, frame, transmission,
 * tyres, colour; the row of the kind under the cursor: scale text_scale * gain + 1 and light 1): a changed value (the current option of the car
 * for the player, modulo the option count) rebuilds the text node; the placement by bar (0, 1, 10: identity scaled on the panel; 2 / 6, 3 / 7, 5 / 9,
 * 4 / 8: on a wheel or body part of the car, 2 / 6 and 5 / 9 turned); then the bar is parented to the header and shown with the light of its kind. */
static void stat_value(const s8 *current, s32 player, s32 car, s32 option_count, s32 want_kind, s32 *selected, f32 *scale, s32 *value)
{
    s32 row = (s32)NAT_AT(car_select_cursor_row, player);

    if (NAT_AT(car_select_rows, player).kind[row] == want_kind) {
        f32 s = pp_text_scale_get();

        *selected = 1;
        *scale = s * car_stat_gain + 1.0f;
    }
    *value = (s16)(current[NAT_IDX(CARS_PER_PLAYER * player + car, 4 * CARS_PER_PLAYER)] % option_count);
}

static void stat_place(StatBar *bar, const CarPartSlot *parts, s32 part, f32 scale, int turn, f32 turn_angle)
{
    s16 node = (s16)parts->details_1C_[part];

    mat3_scale((const f32 (*)[3])scene_node_obj_f32(node, 0), MATRIX(bar->xf.m), scale);
    bar->xf.pos_x = *scene_node_obj_f32(node, 36);
    bar->xf.pos_y = *scene_node_obj_f32(node, 40);
    bar->xf.pos_z = *scene_node_obj_f32(node, 44);
    if (turn)
        mat3_rotate_y(turn_angle, MATRIX(bar->xf.m));
}

void fe_car_stats(s32 player)
{
    f32 axis[3];
    f32 probe[3];
    s32 show = 0;
    s32 car;
    const CarPartSlot *parts;
    s32 i;

    axis[0] = car_stat_axis[0];
    axis[1] = car_stat_axis[1];
    axis[2] = car_stat_axis[2];
    if (!(num_humans < 2))
        return;
    if (game_mode == 2)
        return;
    if (NAT_AT(car_select_confirmed, player) != 1) {
        s32 kind = NAT_AT(car_select_rows, player).kind[NAT_AT(car_select_cursor_row, player)];

        show = kind == 1 || kind == 2 || kind == 3 || kind == 4 || kind == 5;
    }
    if (!show) {
        for (i = 0; i < 11; i++) {
            StatBar *bar = &NAT_AT(car_stat_bars, 11 * player + i);

            if (bar->node == -1)
                continue;
            scene_node_hide(bar->node, 1, ALL_VIEWS);
            scene_node_reparent(bar->node, -1);
        }
        return;
    }
    car = NAT_AT(car_select_car, player);
    parts = &NAT_AT(car_part_slots, car + CARS_PER_PLAYER * player);
    if (car_stat_header == -1) {
        s32 language = (s8)(lang.unk_0_0 - 1);
        s32 title = pp_res_record_find_by_name(car_stat_title_name, 0, (s8)language, 1);
        u32 header = scene_node_create_for_views((u32)title, (u32)addr_of(NAT_AT(models, (s16)parts->id_0[0]).obj), ALL_VIEWS, 0xFFFFFFFFu, 0);

        car_stat_header = (s32)header;
        scene_node_hide((s32)header, 1, ALL_VIEWS);
    } else {
        NAT_AT(models, car_stat_header).obj = NAT_AT(models, (s16)parts->id_0[0]).obj;
    }
    car_stat_lights[1].ambient[0] = (u8)pp_f2i_u32(pp_text_scale_get() * 255.0f);
    mat3_mul_vec3(axis, probe, scene_node_obj_f32((s16)parts->id_0[0], 0));
    {
        u8 dir_x = (u8)pp_f2i_s32(axis[0] * 10.0f);
        u8 dir_y = (u8)pp_f2i_s32(axis[1] * 10.0f);
        u8 dir_z = (u8)pp_f2i_s32(axis[2] * 10.0f);

        car_stat_lights[0].light[0].raw[8] = dir_x;
        car_stat_lights[0].light[0].raw[9] = dir_y;
        car_stat_lights[0].light[0].raw[10] = dir_z;
        car_stat_lights[1].light[0].raw[8] = dir_x;
        car_stat_lights[1].light[0].raw[9] = dir_y;
        car_stat_lights[1].light[0].raw[10] = dir_z;
    }
    {
        const f32 off_x = 0.0f, off_one = 1.0f, off_far = 15.0f;
        const f32 gain = car_stat_gain;
        const u32 view_mask = 1u << (player & 31);

        for (i = 0; i < 11; i++) {
            StatBar *bar = &NAT_AT(car_stat_bars, 11 * player + i);
            u32 kind = NAT_AT(car_stat_bar_kind, i);
            s32 selected = 0;
            s32 value = -1;
            f32 scale = off_one;

            switch (kind < 5 ? kind : 5) {
            case 0: stat_value(car_engine.current, player, car, 5, 3, &selected, &scale, &value); break;
            case 1: stat_value(car_frame.current, player, car, 3, 5, &selected, &scale, &value); break;
            case 2: stat_value(car_trans.current, player, car, 3, 2, &selected, &scale, &value); break;
            case 3: stat_value(car_tire.current, player, car, 4, 4, &selected, &scale, &value); break;
            case 4: stat_value(car_colour.current, player, car, 2, 1, &selected, &scale, &value); break;
            default: break;
            }
            if (value != bar->value) {
                u8 text[64];
                s32 language;
                s32 title;
                u32 node;
                u32 text_addr;

                nat_sprintf((char *)text, (const char *)nat_ptr(NAT_AT(car_stat_format, (s16)kind)), value + 1);
                if (bar->node != -1) {
                    scene_node_release_one(bar->node);
                    bar->node = (s16)0xFFFF;
                    bar->value = (s16)0xFFFF;
                }
                language = (s8)(lang.unk_0_0 - 1);
                text_addr = nat_local_addr(text, sizeof text);
                (void)text_addr;
                title = pp_res_record_find_by_name(text, 0, (s8)language, 1);
                nat_local_release(text);
                /* 0x8008E398 returns 0x8008E26C's v0 (registry sig says 'v') */
                node = sign_extend_call((u32)title, (u32)addr_of(&bar->xf), 0xFFFFFFFFu, 0);
                bar->node = (s16)node;
                scene_node_hide(bar->node, 1, ALL_VIEWS);
                if (nplayers == 1) {
                    bar->xf.pos_x = off_x;
                    bar->xf.pos_y = off_one;
                    bar->xf.pos_z = off_far;
                } else {
                    bar->xf.pos_x = off_x;
                    bar->xf.pos_z = off_far;
                    bar->xf.pos_y = 2.0f;
                }
                bar->value = (s16)value;
            }
            switch (i < 11 ? i : 11) {
            case 0: case 1: case 10:
                mat3_scale(IDENTITY, MATRIX(bar->xf.m), scale);
                bar->xf.pos_x = off_x;
                bar->xf.pos_z = off_x;
                bar->xf.pos_y = gain;
                break;
            case 2: case 6: stat_place(bar, parts, 0, scale, 1, car_stat_turn_a); break;
            case 3: case 7: stat_place(bar, parts, 1, scale, 0, 0.0f); break;
            case 5: case 9: stat_place(bar, parts, 2, scale, 1, car_stat_turn_b); break;
            case 4: case 8: stat_place(bar, parts, 3, scale, 0, 0.0f); break;
            default: break;
            }
            scene_node_reparent(bar->node, (s16)car_stat_header);
            scene_node_show(bar->node, 0, view_mask);
            scene_node_fields_1a_1c_set(bar->node, 1, (u32)addr_of(&car_stat_lights[selected]));
        }
    }
}

/* ---- 0x8039EF08: car select, every frame ---------------------------------
 * Per player p, per car-list entry k (car_select_entries[13 p + k], length car_select_count[p]): the highlight rises by 5 x dt to 1.0 on the selected
 * entry (car_select_list_index[p]), else falls to 0. The heading: confirmed (car_select_confirmed[p]): the spin settles (10 - frame counter < 2: the settle
 * heading; else minus the confirm step, wrapped to (-pi, pi], minus 1 / (9 - frames) of itself, plus the confirm offset); else on a row of kind 11 (the turntable)
 * it eases to 0 (rates by quadrant x dt x 4, plus the turntable bias), otherwise it spins (plus the spin rate x dt, wrapped below 2 pi). The entry's matrix: scale 2.5,
 * rotated by the tilt and the heading; its position (0, y by car % 13 == 10 and one view, 40.5); fe_car_model (car, p, colour (battle team colour or the car's paint),
 * part texture, position, matrix, highlight x 255). With fewer than 3 players (not mode 2) the mirror model in slot 2 (p 0) / 3: car id + 0x1A, matrix scaled 1.2
 * and rolled, position scaled and lowered, alpha / 1.5. On the selected entry: the two name board transforms (scaled 1.3, tilted, rotated by the heading, placed by the view
 * count), and in mode 2 the extra slots 1..car_select_slot_last: the car of the slot's ghost when it changed from the shown one (-1 none: the old model
 * hidden first, alpha 0): its option bytes, wheel scales from the ghost header, the model shown. After the list, one player not in mode 2: fe_car_tint (player 1 not
 * confirmed and his row kind 1..5), fe_car_stats (p). */
static f32 wrap_angle(f32 a, f32 two_pi, f32 pi, f32 neg_pi)
{
    while (pi < a) a = a - two_pi;
    while (a <= neg_pi) a = a + two_pi;
    return a;
}

static void entry_model(s32 car, s32 slot, s32 player, f32 *pos, f32 *mat, u32 alpha)
{
    s32 r = car % CARS_PER_PLAYER;
    u8 red, green;
    s32 blue;

    if (game_mode == 6 && cheats.battle_paint_shop_value == 0) {
        u8 team = NAT_AT(rgb_four, NAT_AT(team_table, player));

        red = green = team;
        blue = team;
    } else {
        s32 o = CARS_PER_PLAYER * player + r;

        red = NAT_AT(car_paint_red, o);
        green = NAT_AT(car_paint_green, o);
        blue = NAT_AT(car_paint_blue, o);
    }
    fe_car_model((s16)car, (s16)slot, red, green, (u8)blue, NAT_AT(car_select_part_texture, player), pos, mat, (u8)alpha);
}

void fe_car_frame(void)
{
    s32 players = num_humans;
    s32 p = 0;
    f32 neg_pi = car_select_neg_pi;
    f32 pi = car_select_pi;
    f32 two_pi = car_select_two_pi;

    if (players <= 0)
        return;
    do {
        s32 count = NAT_AT(car_select_count, p);

        if (count > 0) {
            s32 k = 0;

            do {
                CarSelectEntry *entry = &NAT_AT(car_select_entries, CARS_PER_PLAYER * p + k);
                f32 mat[9];
                f32 pos[3];
                s32 car;
                s32 r;
                s32 alpha;

                /* highlight */
                if (k == NAT_AT(car_select_list_index, p)) {
                    entry->highlight = entry->highlight + 5.0f * tick_dt;
                    if (1.0f < entry->highlight) entry->highlight = 1.0f;
                } else {
                    entry->highlight = entry->highlight - 5.0f * tick_dt;
                    if (entry->highlight < 0.0f) entry->highlight = 0.0f;
                }
                /* heading */
                if (NAT_AT(car_select_confirmed, p) != 0) {
                    s32 frames = 10 - (s32)car_select_confirm_frames;

                    if (frames < 2) {
                        entry->heading = car_select_settle_heading;
                    } else {
                        f32 h = entry->heading - car_select_confirm_step;
                        f32 divisor = (f32)(frames - 1);
                        f32 quotient;

                        h = wrap_angle(h, two_pi, pi, neg_pi);
                        quotient = h / divisor;
                        entry->heading = h - quotient;
                        entry->heading = entry->heading + car_select_confirm_offset;
                    }
                } else if (NAT_AT(car_select_rows, p).kind[NAT_AT(car_select_cursor_row, p)] != 11) {
                    f32 h = entry->heading + car_select_spin_rate * tick_dt;

                    if (two_pi <= h) h = h - two_pi;
                    entry->heading = h;
                } else {
                    f32 h = entry->heading - car_turntable_bias_in;
                    f32 delta;

                    h = wrap_angle(h, two_pi, pi, neg_pi);
                    if (car_turntable_upper < h) {
                        f32 to_go = pi - h;

                        if (car_turntable_rate_a1 * tick_dt * 4.0f < to_go) delta = car_turntable_rate_a2 * tick_dt * 4.0f;
                        else delta = to_go;
                        h = h + delta;
                    } else if (h < car_turntable_lower) {
                        f32 to_go = h + pi;

                        if (car_turntable_rate_b1 * tick_dt * 4.0f < to_go) delta = car_turntable_rate_b2 * tick_dt * 4.0f;
                        else delta = to_go;
                        h = h - delta;
                    } else if (0.0f < h) {
                        if (car_turntable_rate_c1 * tick_dt * 4.0f < h) delta = car_turntable_rate_c2 * tick_dt * 4.0f;
                        else delta = h;
                        h = h - delta;
                    } else {
                        f32 to_go = -h;

                        if (car_turntable_rate_d1 * tick_dt * 4.0f < to_go) delta = car_turntable_rate_d2 * tick_dt * 4.0f;
                        else delta = to_go;
                        h = h + delta;
                    }
                    entry->heading = h + car_turntable_bias_out;
                }
                /* the entry's model */
                mat3_scale(IDENTITY, MATRIX(mat), 2.5f);
                mat3_rotate_x(car_select_tilt, MATRIX(mat));
                mat3_rotate_y(entry->heading, MATRIX(mat));
                car = entry->car;
                r = car % CARS_PER_PLAYER;
                pos[0] = 0.0f;
                pos[1] = r == 10 ? (nplayers == 1 ? car_select_y_hatch_single : car_select_y_hatch_split)
                                 : (nplayers == 1 ? car_select_y_single : car_select_y_split);
                pos[2] = 40.5f;
                alpha = (s32)(pp_f2i_u32(entry->highlight * 255.0f) & 0xFFu);
                entry_model(car, p, p, pos, mat, (u32)alpha);
                /* the mirror model (fewer than 3 players) */
                if (num_humans < 3 && game_mode != 2) {
                    s32 mirror_slot = p != 0 ? 3 : 2;
                    f32 mirror[9];
                    f32 mirror_pos[3];
                    f32 scale;
                    f32 lowered;
                    CarSelectEntry *mirror_entry;
                    f32 fa;

                    mat3_scale((const f32 (*)[3])mat, MATRIX(mirror), 1.2f);
                    mat3_rotate_z(car_select_mirror_roll, MATRIX(mirror));
                    scale = car_select_mirror_scale;
                    r = entry->car % CARS_PER_PLAYER;
                    mirror_pos[0] = pos[0] * scale;
                    lowered = pos[1] * scale;
                    mirror_pos[2] = pos[2] * scale;
                    mirror_pos[1] = r == 10 ? lowered - 4.0f : lowered - 2.5f;
                    mirror_entry = &NAT_AT(car_select_entries, CARS_PER_PLAYER * mirror_slot + k);
                    mirror_entry->car = (s8)(entry->car + 0x1A);
                    fa = (f32)alpha;
                    entry_model(mirror_entry->car, mirror_slot, p, mirror_pos, mirror, pp_f2i_u32(fa / 1.5f));
                }
                /* the selected entry: name boards, mode-2 slots */
                if (k == NAT_AT(car_select_list_index, p)) {
                    NameBoard *board = &NAT_AT(car_name_boards, p);
                    Xform *b0 = &board->board[0];
                    Xform *b1 = &board->board[1];

                    mat3_scale(IDENTITY, MATRIX(b0->m), 1.3f);
                    mat3_scale(IDENTITY, MATRIX(b1->m), 1.3f);
                    mat3_rotate_x(car_select_board_tilt_a, MATRIX(b0->m));
                    mat3_rotate_x(car_select_board_tilt_b, MATRIX(b1->m));
                    mat3_rotate_y(entry->heading, MATRIX(b0->m));
                    if (nplayers == 1) {
                        f32 y = car_select_board_y_single;

                        b0->pos_x = 0.0f;
                        b1->pos_x = 0.0f;
                        b0->pos_z = 45.0f;
                        b1->pos_z = 45.0f;
                        b0->pos_y = y;
                        b1->pos_y = y;
                    } else {
                        f32 y = car_select_board_y_split;

                        b0->pos_x = 0.0f;
                        b1->pos_x = 0.0f;
                        b0->pos_y = y;
                        b1->pos_y = y;
                        b0->pos_z = 45.0f;
                        b1->pos_z = 45.0f;
                    }
                    if (game_mode == 2 && car_select_slot_last + 1 >= 2) {
                        s32 slot = 1;

                        do {
                            const GhostHeader *ghost = slot_ghost(slot);

                            if (ghost == NULL || NAT_AT(car_select_slot_car, slot) != GHOST_CAR(ghost)) {
                                s32 shown = NAT_AT(car_select_slot_car, slot);

                                if (shown != -1) {
                                    fe_car_model(NAT_AT(car_select_entries, CARS_PER_PLAYER * slot + shown).car, (s16)slot, 0, 0, 0, 0, pos, mat, 0);
                                    ghost = slot_ghost(slot);
                                }
                            }
                            if (ghost != NULL) {
                                s32 model_id = GHOST_CAR(ghost);
                                s32 o13 = CARS_PER_PLAYER * slot + model_id;
                                CarSelectEntry *slot_entry = &NAT_AT(car_select_entries, o13);

                                NAT_AT(car_select_slot_car, slot) = (s16)model_id;
                                slot_entry->car = (s8)o13;
                                NAT_AT(car_tire.current, o13) = (s8)(u8)GHOST_TIRE(ghost);
                                NAT_AT(car_tex_index, CARS_PER_PLAYER + o13) = (s8)(u8)GHOST_TYRE(ghost);
                                NAT_AT(wheel_scale_front, CARS_PER_PLAYER + o13) = (f32)GHOST_WHEEL_FRONT(ghost) / 100.0f + 0.75f;
                                NAT_AT(wheel_scale_rear, CARS_PER_PLAYER + o13) = (f32)GHOST_WHEEL_REAR(ghost) / 100.0f + 0.75f;
                                fe_car_model(slot_entry->car, (s16)slot, GHOST_PAINT_R(ghost), GHOST_PAINT_G(ghost), (u8)GHOST_PAINT_B(ghost), 0, pos, mat, 0xFF);
                            }
                            slot++;
                        } while (slot < car_select_slot_last + 1);
                    }
                }
                k++;
            } while (k < NAT_AT(car_select_count, p));
            players = num_humans;
        }
        if (players == 1 && game_mode != 2) {
            s32 tint_flag = 0;

            if (car_select_confirmed[0] == 0) {
                s32 kind = NAT_AT(car_select_rows, p).kind[NAT_AT(car_select_cursor_row, p)];

                tint_flag = kind == 1 || kind == 2 || kind == 3 || kind == 4 || kind == 5;
            }
            fe_car_tint(tint_flag);
            fe_car_stats(p);
            players = num_humans;
        }
        p++;
    } while (p < players);
}

/* ---- dispatch entries (image A) ------------------------------------------- */
#define RET0 PPRet r; memset(&r, 0, sizeof r)
static PPRet t_frame(const PPArg *a) { RET0; (void)a; fe_car_frame(); return r; }
static PPRet t_model(const PPArg *a)
{
    RET0;
    f32 pos[3], mat[9];
    s32 i;

    for (i = 0; i < 3; i++)
        pos[i] = nt_rdf(a[6].v.i + 4u * (u32)i);
    for (i = 0; i < 9; i++)
        mat[i] = nt_rdf(a[7].v.i + 4u * (u32)i);
    fe_car_model((s16)a[0].v.i, (s16)a[1].v.i, (u8)a[2].v.i, (u8)a[3].v.i, (u8)a[4].v.i, (s16)a[5].v.i, pos, mat, (u8)a[8].v.i);
    return r;
}
static PPRet t_snd(const PPArg *a)
{
    RET0;
    u32 *out = (u32 *)nat_map_host(a[2].v.i);

    r.i = (u32)fe_car_snd_alloc((s16)a[0].v.i, (s16)a[1].v.i, out);
    return r;
}
static PPRet t_tint(const PPArg *a) { RET0; fe_car_tint((s32)a[0].v.i); return r; }
static PPRet t_stats(const PPArg *a) { RET0; fe_car_stats((s32)a[0].v.i); return r; }
static PPRet t_wheels(const PPArg *a) { RET0; fe_car_wheels((s16)a[0].v.i, (s16)a[1].v.i); return r; }
static PPRet t_sndrel(const PPArg *a) { RET0; fe_car_snd_release((s32)a[0].v.i); return r; }
static const PPPortInfo e_frame = { "fe_car_frame", 0x8039EF08u, "", 'v', 32, t_frame, 'A' };
static const PPPortInfo e_model = { "fe_car_model", 0x80390DCCu, "iiiiiiiii", 'v', 32, t_model, 'A' };
static const PPPortInfo e_snd = { "fe_car_snd_alloc", 0x80390BC0u, "iii", 'i', 32, t_snd, 'A' };
static const PPPortInfo e_tint = { "fe_car_tint", 0x8039ED20u, "i", 'v', 32, t_tint, 'A' };
static const PPPortInfo e_stats = { "fe_car_stats", 0x8039E444u, "i", 'v', 32, t_stats, 'A' };
static const PPPortInfo e_sndrel = { "fe_car_snd_release", 0x80390D2Cu, "i", 'v', 32, t_sndrel, 'A' };
static const PPPortInfo e_wheels = { "fe_car_wheels", 0x80390A28u, "ii", 'v', 32, t_wheels, 'A' };
const PPPortInfo *const fe10_carfns2_entries[] = { &e_frame, &e_model, &e_snd, &e_tint, &e_stats, &e_wheels, &e_sndrel, NULL };
const PPPortInfo *const fe10_carfns2_pending[] = { NULL };

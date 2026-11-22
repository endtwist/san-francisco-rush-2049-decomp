/*
 * boot_mode — the SELECT MODE screen (front-end state 0x40).
 *
 * Overlay (image A) functions, hand-ported from the ROM in boot reach order. They supersede
 * the front-end lane's register-level versions (frontend/fe_mode_select.c, fe_t3_gen.c),
 * which the boot run does not use. fe_mode_enabled (0x80399394) tests whether mode `item`
 * is enabled; fe_mode_setup (0x803998C0) builds the screen; fe_mode_animate (0x803993EC)
 * animates the rows each frame; fe_mode_screen (0x80399D10) runs the state.
 *
 * Native: the overlay data is the model's. mode_records holds the 13 records (the seven modes SINGLE RACE,
 * PRACTICE, GHOST RACE, CIRCUIT, STUNT, OBSTACLE, BATTLE; record 7 the spinning selection bar; records 8 to 12
 * the fixed scenery text): the string id (an index into mode_names), the scene object handle, the eased highlight
 * level and a transform with position. mode_active is the set-up flag, fe_ovl_803B4638 the snap flag, scale,
 * spacing and the first row's position, mode_select_depth the projection depth, mode_enabled the enabled flags
 * [(players - 1) * 7 + mode], mode_sel the selection, mode_confirm the confirm state (1 A, 2 back); mode_consts,
 * mode_names_text and mode_names are the layout constants, texture names and row names. Frame slots are locals.
 * The text, scene node, matrix and texture callees are called directly with typed pointers; the two callees
 * that still take a record by its N64 address (sign_extend_call with the row transform, NewMultiBlit with the
 * sound's blit descriptor) get nat_map_n64 of the typed object.
 * Globals: any_edge (pad-1 edge word: A 1, B 2, start 4, up 0x400, down 0x800), num_humans (players), game_mode
 * (the chosen mode), abort_flag (the link flag).
 *
 * ROM: 0x80399394  fe_mode_enabled
 * ROM: 0x803998C0  fe_mode_setup
 * ROM: 0x803993EC  fe_mode_animate
 * ROM: 0x80399D10  fe_mode_screen
 */
#include "boot.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "rom_calls.h"
#undef sign_extend_call
#undef scene_node_hide
#undef scene_node_show
#undef scene_node_color_set
#undef mat3_scale
#undef mat3_tilt_x
#undef mat3_turn_z
#undef mat3_copy
#undef view_records_reset_all
#undef view_frame_quads_create
#undef view_frame_quads_free
#undef controller_and_player_input_clear
#undef RemoveBlit
#undef scene_node_release_one
#undef set_next_game_state
#undef menu_input_sound_play
#undef menu_input_sound_updown
#undef pak_present_get
#undef visual_objects_update
#undef profile_mode_get
#undef unl_any_track

#define MODES 7              /* mode_records[0 .. 6]: the modes */
#define RECORD_COUNT 13
#define RECORD_BAR 7         /* the spinning selection bar */
#define RECORD_SCENERY 8     /* 8 .. 12: the scenery text */

void fe_marker_follow(f32 *spd, f32 *pos, f32 tgt, f32 f2);   /* boot_menu.c */
void fe_mode_setup(void);
void fe_mode_animate(void);
s32 fe_mode_enabled(s32 item);

void pp_visual_objects_update(s32 action);
void pp_view_frame_quads_create(void);
void pp_view_frame_quads_free(void);
void pp_view_records_reset_all(void);
void controller_and_player_input_clear(void);
s32 pp_res_record_find_by_name(const u8 *name, s8 first, s8 last, s8 complain);
s32 pp_sign_extend_call(u32 value, u32 data, s32 index, u32 flags);
void *pp_MBOX_FindTexture_Err(const char *name, s16 *out, s8 lo, s8 hi, s32 err);
void pp_scene_node_tex_set(s16 node_index, s32 value, s32 word);
void scene_node_color_set(s16 index, const u32 *color);
void scene_node_hide(s32 node, s32 mode, u32 views);
void scene_node_show(s32 node, s32 mode, u32 views);
void scene_node_release_one(s16 index);
void mat3_scale(const f32 (*src)[3], f32 (*dst)[3], f32 scale);
void mat3_tilt_x(f32 angle, f32 (*uv)[3]);
void mat3_turn_z(f32 angle, f32 (*uv)[3]);
void mat3_copy(const f32 *src, f32 *dst);
void RemoveBlit(Blit *blit);
s32 pp_unl_any_track(s32 idx);
u8 pp_profile_mode_get(ProfileRef *profile);
void pp_set_next_game_state(s32 arg0);
void pp_menu_input_sound_play(s32 arg0);
void pp_menu_input_sound_updown(s32 arg0);
s8 pp_pak_present_get(s32 port);

/* the ROM's 3x3 identity at 0x8011418C (the matrix every row starts from) */
static const f32 identity[9] = { 1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f };

typedef f32 (*Mat3)[3];

/* the last bank of the resource tables: (s8)(language byte - 1), the column every text lookup uses */
static s8 last_bank(void) { return (s8)(lang.unk_0_0 - 1); }

static Mat3 mat_of(ModeRecord *rec) { return (Mat3)rec->xf.m; }

/* the record's matrix set to the identity (the ROM copies 36 bytes: the position stays) */
static void matrix_identity(ModeRecord *rec) { memcpy(rec->xf.m, identity, sizeof identity); }

/* binds the texture named `name` (looked up in the loaded banks) to the scene object of `rec` */
static void bind_text(const ModeRecord *rec, const u8 *name)
{
    s16 id;
    void *entry = pp_MBOX_FindTexture_Err((const char *)name, &id, 0, last_bank(), 1);

    pp_scene_node_tex_set((s16)rec->handle, (s32)nat_map_n64(entry), -1);
}

/* 0x80399394 (mode `item` enabled): mode_enabled[(players - 1) * 7 + item]; OBSTACLE (5) also needs the unlock test
 * unl_any_track (0x12). */
s32 fe_mode_enabled(s32 item)
{
    s32 v = NAT_AT(mode_enabled, (num_humans - 1) * 7 + item);

    if (item == 5 && pp_unl_any_track(0x12) == 0) v = 0;
    return v;
}

/* 0x803998C0 (SELECT MODE set-up, while the screen is not set up): visual objects, the frame quads; the 13
 * records whose handle is -1 get an identity matrix, their string object (the record of the mode's name, then its
 * scene object, with flag 0x42000 for ids 0 / 1 else 0) and the style word (scene_node_color_set); the scenery
 * texts bound to records 7, 8, 10, 12 with matrices tilted by the scenery angle (a turn on record 9, scale 0.5
 * on records 8 and 10) at the scenery positions (y scenery_y, z 100; record 12: 0, 115, 200); set up, snap, the
 * screen's sound, confirm 0; the selection from player 1's mode (1 to 6 kept, else 0); set up 1. */
void fe_mode_setup(void)
{
    u32 style = mode_select_style;
    s32 r;
    u32 v;

    pp_visual_objects_update(1);
    pp_view_frame_quads_create();
    for (r = 0; r != RECORD_COUNT; r++) {
        ModeRecord *rec = &mode_records[r];
        s32 str;
        u32 id;
        u32 fl;
        s32 h;

        if (rec->handle != -1)
            continue;
        matrix_identity(rec);
        str = pp_res_record_find_by_name((const u8 *)nat_map_host(NAT_AT(mode_names, rec->string_id)), 0, last_bank(), 1);
        id = rec->string_id;
        fl = id == 0 || id == 1 ? 0x42000u : 0u;
        h = pp_sign_extend_call((u32)str, nat_map_n64(&rec->xf), -1, fl);
        rec->handle = h;
        scene_node_color_set((s16)h, &style);
    }
    {
        ModeRecord *bar = &mode_records[RECORD_BAR];
        ModeRecord *s1 = &mode_records[RECORD_SCENERY];
        ModeRecord *s2 = &mode_records[RECORD_SCENERY + 1];
        ModeRecord *s3 = &mode_records[RECORD_SCENERY + 2];
        ModeRecord *s4 = &mode_records[RECORD_SCENERY + 3];
        ModeRecord *s5 = &mode_records[RECORD_SCENERY + 4];
        const f32 ang = mode_consts.scenery_tilt, y = mode_consts.scenery_y, z = 100.0f;

        bind_text(bar, mode_names_text.bar);
        bind_text(s1, mode_names_text.scenery_1);
        matrix_identity(s1);
        mat3_tilt_x(ang, mat_of(s1));
        s1->xf.pos_y = y;
        s1->xf.pos_z = z;
        s1->xf.pos_x = mode_consts.scenery_a_x;
        mat3_scale(mat_of(s1), mat_of(s1), 0.5f);
        matrix_identity(s2);
        mat3_tilt_x(ang, mat_of(s2));
        mat3_turn_z(mode_consts.scenery_b_turn, mat_of(s2));
        s2->xf.pos_y = y;
        s2->xf.pos_z = z;
        s2->xf.pos_x = mode_consts.scenery_b_x;
        bind_text(s3, mode_names_text.scenery_2);
        matrix_identity(s3);
        mat3_tilt_x(ang, mat_of(s3));
        s3->xf.pos_y = y;
        s3->xf.pos_z = z;
        s3->xf.pos_x = mode_consts.scenery_c_x;
        mat3_scale(mat_of(s3), mat_of(s3), 0.5f);
        matrix_identity(s4);
        mat3_tilt_x(ang, mat_of(s4));
        s4->xf.pos_y = y;
        s4->xf.pos_z = z;
        s4->xf.pos_x = mode_consts.scenery_d_x;
        bind_text(s5, mode_names_text.scenery_3);
        matrix_identity(s5);
        mat3_tilt_x(ang, mat_of(s5));
        s5->xf.pos_y = 115.0f;
        s5->xf.pos_x = 0.0f;
        s5->xf.pos_z = 200.0f;
    }
    mode_active = 1;
    fe_ovl_803B4638.mode_select_snap = 1;
    pp_view_records_reset_all();
    mode_screenobj = NewMultiBlit(0, 0, nat_map_n64(&mode_select_blit), 1);
    mode_confirm = 0;
    controller_and_player_input_clear();
    v = pp_profile_mode_get((ProfileRef *)(void *)players[0].handle_48);
    mode_sel = v;
    mode_sel = v - 1 < 6 ? v : 0;
    mode_setup = 1;
}

/* 0x803993EC (SELECT MODE per-frame animation while the screen is set up): per mode k (y from mode_select_y0 stepping
 * down by spacing * scale per enabled mode) the highlight eases (rate ease_rate * dt) up to highlight_on when selected /
 * down to 0 (snap right away on the first pass), identity matrix, position (x0, y, z; y follows the target by at most
 * 180 * dt unless snapping), tilt highlight - angle_offset, the text style (row_lit when the highlight is above
 * angle_offset, else row_dim), shown or hidden by fe_mode_enabled. Then the spinning selection bar (record 7,
 * angle += bar_spin * dt modulo, at x0 - 80, the selected row's y projected (y * depth / z), following its target
 * at speed mode_select_marker_speed (fe_marker_follow) unless snapping; identity, turn, tilt angle_offset, scale 0.4);
 * snap 0. */
void fe_mode_animate(void)
{
    f32 prev_row[3];
    f32 prev_bar[3];
    f32 sel_y = 0.0f;
    f32 f20;
    s32 k;

    if (mode_active == 0)
        return;
    {
        const f32 f30 = mode_consts.angle_offset, f28 = mode_consts.ease_rate, f24 = 180.0f, f26 = 0.0f;
        const f32 f22 = mode_consts.highlight_on;
        ModeRecord *bar = &mode_records[RECORD_BAR];

        f20 = fe_ovl_803B4638.mode_select_y0;
        for (k = 0; k != MODES; k++) {
            ModeRecord *rec = &mode_records[k];
            u32 sn;

            if ((u32)k == mode_sel) {
                f32 f0 = rec->highlight;

                sel_y = f20;
                if (f0 < f22) { rec->highlight = f0 + f28 * tick_dt; f0 = rec->highlight; }
                if (f22 < f0) rec->highlight = f22;
                else if (fe_ovl_803B4638.mode_select_snap == 1) rec->highlight = f22;
            } else {
                f32 f0 = rec->highlight;

                if (f26 < f0) { rec->highlight = f0 - f28 * tick_dt; f0 = rec->highlight; }
                if (f0 < f26) rec->highlight = f26;
                else if (fe_ovl_803B4638.mode_select_snap == 1) rec->highlight = f26;
            }
            matrix_identity(rec);
            prev_row[0] = rec->xf.pos_x;
            prev_row[1] = rec->xf.pos_y;
            prev_row[2] = rec->xf.pos_z;
            sn = fe_ovl_803B4638.mode_select_snap;
            rec->xf.pos_y = f20;
            rec->xf.pos_x = fe_ovl_803B4638.mode_select_x0;
            rec->xf.pos_z = fe_ovl_803B4638.mode_select_z;
            if (sn == 0) {
                f32 f2 = prev_row[1], f0 = rec->xf.pos_y;

                if (f2 + f24 * tick_dt < f0) { rec->xf.pos_y = f2 + f24 * tick_dt; f0 = rec->xf.pos_y; }
                if (f0 < f2 - f24 * tick_dt) rec->xf.pos_y = f2 - f24 * tick_dt;
            }
            mat3_tilt_x(rec->highlight - f30, mat_of(rec));
            bind_text(rec, f30 < rec->highlight ? mode_names_text.row_lit : mode_names_text.row_dim);
            if (fe_mode_enabled(k) == 0) {
                scene_node_hide(rec->handle, 0, 0xF);
            } else {
                scene_node_show(rec->handle, 0, 0xF);
                f20 = f20 - fe_ovl_803B4638.mode_select_spacing * fe_ovl_803B4638.mode_select_scale;
            }
        }
        prev_bar[0] = bar->xf.pos_x;
        prev_bar[1] = bar->xf.pos_y;
        prev_bar[2] = bar->xf.pos_z;
        {
            f32 f2 = mode_consts.bar_spin;
            f32 f0;

            bar->highlight = bar->highlight + f2 * tick_dt;
            f0 = bar->highlight;
            if (f2 < f0) bar->highlight = f0 - f2;
        }
        mat3_copy(identity, bar->xf.m);
        bar->xf.pos_x = fe_ovl_803B4638.mode_select_x0 - 80.0f;
        {
            f32 d = mode_select_depth;

            bar->xf.pos_z = d;
            bar->xf.pos_y = (sel_y * d) / fe_ovl_803B4638.mode_select_z;
        }
        if (fe_ovl_803B4638.mode_select_snap == 0)
            fe_marker_follow(&fe_ovl_803B9A84.mode_select_marker_speed, &bar->xf.pos_y, prev_bar[1], fe_ovl_803B4638.mode_select_scale);
        mat3_turn_z(bar->highlight, mat_of(bar));
        mat3_tilt_x(f30, mat_of(bar));
        mat3_scale(mat_of(bar), mat_of(bar), 0.4f);
    }
    fe_ovl_803B4638.mode_select_snap = 0;
}

/* the three identical exit sequences of 0x80399D10: the mode objects released (scene_node_release_one of each
 * handle, then -1), not set up, the screen's sound stopped, the frame quads freed, the screen's set-up flag cleared */
static void mode_exit(void)
{
    s32 r;
    u32 snd;

    for (r = 0; r != RECORD_COUNT; r++) {
        ModeRecord *rec = &mode_records[r];

        if (rec->handle == -1) continue;
        scene_node_release_one((s16)rec->handle);
        rec->handle = -1;
    }
    mode_active = 0;
    snd = mode_screenobj;
    if (snd != 0) {
        RemoveBlit((Blit *)nat_map_host(snd));
        mode_screenobj = 0;
    }
    pp_view_frame_quads_free();
    mode_setup = 0;
}

/* the selection moved on to the next enabled mode, wrapping from 6 to 0 */
static void select_next_enabled(void)
{
    for (;;) {
        s32 a = (s32)mode_sel + 1;

        mode_sel = (u32)a;
        if (a >= MODES) { mode_sel = 0; a = 0; }
        if (fe_mode_enabled(a)) break;
    }
}

/* 0x80399D10 (SELECT MODE, front-end state 0x40). Entry while the "entered" flag (gstate_latch) != 1: entered from
 * itself -> flag 1; else straight on to 0x4000 (if the flag was 0x4000) or SELECT TRACK 0x80. Set up once
 * (fe_mode_setup); the selection moves down to an enabled mode; the animation; pad-1 edges: A / B -> confirm 1,
 * start -> confirm 2 (menu input sound), up / down move to the previous / next enabled mode with wrap (menu input
 * sound). A player whose pad is gone, or the link flag: exit to the players screen 0x20 / state 4. Confirm 1: the
 * chosen mode -> game_mode, state 0x80 (CIRCUIT 3: 0x4000); confirm 2: back to the players screen 0x20. */
void fe_mode_screen(void)
{
    u32 e = gstate_latch;
    u32 ed;
    s32 i;
    u32 c;

    if (e != 1) {
        if (gstate == e) gstate_latch = 1;
        else {
            pp_set_next_game_state(e == 0x4000 ? 0x4000 : 0x80);
            return;
        }
    }
    if (mode_setup == 0) fe_mode_setup();
    if (fe_mode_enabled((s32)mode_sel) == 0)
        select_next_enabled();
    fe_mode_animate();
    ed = any_edge;
    if (ed & 3) {
        pp_menu_input_sound_play((s32)ed);
        mode_confirm = 1;
    } else if (ed & 4) {
        pp_menu_input_sound_play((s32)ed);
        mode_confirm = 2;
    } else if (ed & 0x400) {
        pp_menu_input_sound_updown((s32)ed);
        for (;;) {
            s32 a = (s32)mode_sel - 1;

            mode_sel = (u32)a;
            if (a < 0) { a = 6; mode_sel = 6; }
            if (fe_mode_enabled(a)) break;
        }
    } else if (ed & 0x800) {
        pp_menu_input_sound_updown((s32)ed);
        select_next_enabled();
    }
    for (i = 0; i < num_humans; i++) {
        ProfileRef *profile = (ProfileRef *)(void *)NAT_AT(players, i).handle_48;
        PakNoteHandle *note = profile->slot->note;

        if (note == NULL) continue;
        if (pp_pak_present_get(note->note->port) != 0) {
            mode_exit();
            pp_set_next_game_state(0x20);
            return;
        }
    }
    if (abort_flag != 0) {
        mode_exit();
        pp_set_next_game_state(4);
        return;
    }
    if (mode_confirm == 0) return;
    mode_exit();
    c = mode_confirm;
    if (c == 1) {
        u32 sel = mode_sel;

        if (sel < 7) {
            game_mode = (s32)sel;
            pp_set_next_game_state(sel == 3 ? 0x4000 : 0x80);
        }
    } else if (c == 2) {
        pp_set_next_game_state(0x20);
    }
    mode_confirm = 0;
}

#define RET0 PPRet r; memset(&r, 0, sizeof r)
static PPRet t_screen(const PPArg *a) { RET0; (void)a; fe_mode_screen(); return r; }
static PPRet t_setup(const PPArg *a) { RET0; (void)a; fe_mode_setup(); return r; }
static PPRet t_anim(const PPArg *a) { RET0; (void)a; fe_mode_animate(); return r; }
static PPRet t_en(const PPArg *a) { RET0; r.i = (u32)fe_mode_enabled((s32)a[0].v.i); return r; }
const PPPortInfo fe_80399D10 = { "fe_mode_screen", 0x80399D10u, "", 'v', 32, t_screen, 'h' };
const PPPortInfo fe_803998C0 = { "fe_mode_setup", 0x803998C0u, "", 'v', 32, t_setup, 'h' };
const PPPortInfo fe_803993EC = { "fe_mode_animate", 0x803993ECu, "", 'v', 32, t_anim, 'h' };
const PPPortInfo fe_80399394 = { "fe_mode_enabled", 0x80399394u, "i", 'i', 32, t_en, 'h' };

/*
 * fe10_trackframe — per-frame functions of the SELECT TRACK screen.
 *
 * fe_track_frame is the screen's per-frame update; fe_track_rows updates the rows, fe_track_light the lighting, fe_track_venue_load, fe_track_venue_anim and fe_track_venue_draw load, animate and draw the venue
 * model, and fe_track_snd_stop and fe_track_snd_release stop and release the screen's sounds. The functions use the screen's state in the front-end overlay (fe_ovl, the venue and row records), the camera and the
 * frame time.
 *
 * ROM: 0x8038C5EC (840 bytes)  fe_track_frame
 * ROM: 0x8038BBB4 (2616 bytes)  fe_track_rows
 * ROM: 0x8038AE50 (88 bytes)  fe_track_snd_stop
 * ROM: 0x8038B388 (100 bytes)  fe_track_snd_release
 * ROM: 0x8038AEB0 (1240 bytes)  fe_track_venue_load
 * ROM: 0x8038B3EC (1096 bytes)  fe_track_venue_anim
 * ROM: 0x8038A820 (1168 bytes)  fe_track_venue_draw
 * ROM: 0x8038A634 (492 bytes)  fe_track_light
 *
 * Native: the rows are fe_ovl_track_rows (a row's second text is record 21 + k), the venues fe_ovl_track_venues (record 19 is the heading: its matrix and position are the venue-copy model's transform), the
 * carousel fe_ovl_track_carousel, the transforms Xform records and the display list and vertex blocks of the venue models typed pointers (track_venue_dl, track_vertex_block, track_dl_block: one block each, written by
 * element address). The matrix, blit, scene-node and resource callees are called directly (under the harness NAT_CALL replays the recorded registry call with the N64 operands of the original, locals at the
 * address their slot had in its frame); the matrix operations are `static` wrappers over them. The names of the overlay's tuning values (track_* globals) are proposals taken from what the code does with them.
 * The colour word of the rows' vertices keeps its fourth byte between rows as the original's frame slot did; the byte starts as the frame held it (harness) and as 0 in the end state.
 */
#include "pp_rt.h"
#include <math.h>
#include <string.h>
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "native/nat_stage.h"
#include "rom_calls.h"

#undef fe_track_light

/* the gfx-task busy-wait: the host hands hardware time on through the race-load hook (as fe10_track.c gfx_wait) */
extern void (*race_load_spin_hook)(void);

extern void (RemoveBlit)(Blit *blit);                                   /* hud/RemoveBlit.c */
extern Blit *pp_NewBlit(u32 owner, s32 x, s32 y);                       /* hud/NewBlit.c */
extern void pp_UpdateBlit(Blit *spr);                                   /* hud/UpdateBlit.c */
extern void (scene_node_release_one)(s16 index);                        /* render/scene_node_release_one.c */
extern void (scene_node_color_set)(s16 index, const u32 *color);        /* render/scene_node_color_set.c */
extern void (scene_node_hide)(s32 node, s32 mode, u32 views);           /* render/scene_node_hide.c */
extern void (scene_node_show)(s32 node, s32 mode, u32 views);           /* render/scene_node_show.c */
extern void pp_scene_node_tex_set(s16 node_index, s32 value, s32 word); /* render/scene_node_tex_set.c */
extern void (mat3_scale)(const f32 (*src)[3], f32 (*dst)[3], f32 scale);   /* math/mat3_scale.c */
extern void (mat3_tilt_x)(f32 angle, f32 (*uv)[3]);                     /* math/mat3_tilt_x.c */
extern void (mat3_turn_z)(f32 angle, f32 (*uv)[3]);                     /* math/mat3_turn_z.c */
extern void (mat3_rotate_y)(f32 angle, f32 (*uv)[3]);                   /* math/mat3_rotate_y.c */
extern void (mat3_scale_rows)(const f32 (*src)[3], f32 (*dst)[3], f32 sx, f32 sy, f32 sz);   /* math/mat3_scale_rows.c */
extern void (mat3_rows_rotate_y)(f32 angle, f32 (*rows)[3]);            /* render/mat3_rows_rotate_y.c */
extern s32 pp_res_record_find_by_name(const u8 *name, s8 first, s8 last, s8 complain);   /* frontend/res_record_find_by_name.c */
extern s32 pp_sign_extend_call(u32 value, u32 data, s32 index, u32 flags);   /* math/sign_extend_call.c */
extern void *pp_MBOX_FindTexture_Err(const char *name, s16 *out, s8 lo, s8 hi, s32 err);   /* hud/MBOX_FindTexture_Err.c */
extern s32 fe_track_row_ok(s32 k);                                      /* frontend/fe10_tracksetup.c */

void fe_track_snd_stop(void);
void fe_track_snd_release(void);
void fe_track_light(s32 snap);
void fe_track_venue_load(void);
void fe_track_venue_anim(void);
void fe_track_venue_draw(void);
void fe_track_rows(void);
void fe_track_frame(void);

#define VENUE_HEADING 19        /* the venue record of the heading (the rows 0..18 are the venues) */
#define ROW_COUNT 21            /* the rows of the list; a row's second text is record ROW_COUNT + k */
#define TRACK_VENUES 6          /* the venues 0..5 are tracks (their models are copies of the overlay's data) */
#define LIGHT_ALPHA_SCALE 192
#define DL_HEADING 6            /* the heading's display list and vertex block are record 6 of track_venue_dl */

#define MAT(m) ((f32 (*)[3])(m))
#define CMAT(m) ((const f32 (*)[3])(m))

static const f32 identity_matrix[9] = { 1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f };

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

static void m_rows_rotate_y(f32 angle, f32 *m)
{
    NAT_CALL(mat3_rows_rotate_y(angle, mat_n64(m)), (mat3_rows_rotate_y)(angle, MAT(m)));
}

static void m_scale_rows(f32 *m, f32 sx, f32 sy, f32 sz)
{
    NAT_CALL(mat3_scale_rows(mat_n64(m), mat_n64(m), sx, sy, sz), (mat3_scale_rows)(CMAT(m), MAT(m), sx, sy, sz));
}

/* a call of one of this file's no-argument functions as the recording has it, under the harness */
static void replay_v0(u32 entry, const char *name)
{
    pp_call_v(entry, "", name, 0);
}

static void tf_gfx_wait(void)
{
    while (taskcount != 0) {
        if (!race_load_spin_hook)
            pp_fault("fe10: gfx task count != 0 and no host spin hook", 0);
        race_load_spin_hook();
    }
}

/* the last bank of the language resource: the screen's text resources are looked up in banks 0 .. last */
static s8 last_bank(void)
{
    return (s8)(lang.unk_0_0 - 1);
}

/* whether row k is offered in this mode and venue (the ROM passes k in a1; a0 is not an input) */
static s32 row_ok(s32 k)
{
    s32 ok;

    NAT_CALL(ok = (s32)pp_call_i(0x8038ACB0u, "i", "fe_track_row_ok", 1, pp_ai((u32)k)), ok = fe_track_row_ok(k));
    return ok;
}

/* a blit object by the handle word the overlay keeps it under */
static Blit *blit_of(u32 handle)
{
    return (Blit *)nat_ptr(handle);
}

static Blit *new_blit(u32 owner, s32 x, s32 y)
{
    Blit *b;

    NAT_CALL(b = blit_of(NewBlit(owner, x, y)), b = pp_NewBlit(owner, x, y));
    return b;
}

static void update_blit(Blit *b)
{
    NAT_CALL(UpdateBlit(nat_map_n64(b)), pp_UpdateBlit(b));
}

static void remove_blit(u32 handle)
{
    NAT_CALL(RemoveBlit(handle), (RemoveBlit)(blit_of(handle)));
}

/* the vertex and the display list command at element i of a block (the blocks are made at their addresses, 16 and 8 bytes apart) */
static VtxRec *vtx_at(const VtxRec *base, s32 i)
{
    return (VtxRec *)nat_obj_at(NAT_SID_VtxRec, nat_map_n64(base) + (u32)i * 16u);
}

static GfxCmd *cmd_at(const GfxCmd *base, s32 i)
{
    return (GfxCmd *)nat_obj_at(NAT_SID_GfxCmd, nat_map_n64(base) + (u32)i * 8u);
}

static void cmd_set(GfxCmd *base, s32 *n, u32 w0, u32 w1)
{
    GfxCmd *c = cmd_at(base, *n);

    c->w1 = w1;
    c->w0 = w0;
    *n = *n + 1;
}

/* 0x8038AE50: the two venue sounds stopped and cleared when set. */
void fe_track_snd_stop(void)
{
    if (fe_ovl.track_select_venue_sound != 0) {
        remove_blit(fe_ovl.track_select_venue_sound);
        fe_ovl.track_select_venue_sound = 0;
    }
    if (fe_ovl.track_select_venue_sound_2 != 0) {
        remove_blit(fe_ovl.track_select_venue_sound_2);
        fe_ovl.track_select_venue_sound_2 = 0;
    }
}

/* the name object released (index in its low halfword) when set, and the gfx-task wait */
static void name_object_release(void)
{
    s32 h = fe_ovl.track_select_name_object;

    if (h != -1) {
        NAT_CALL(scene_node_release_one((s32)(s16)h), (scene_node_release_one)((s16)h));
        fe_ovl.track_select_name_object = -1;
    }
}

/* 0x8038B388: the sounds stopped, the name object released, the gfx-task wait. */
void fe_track_snd_release(void)
{
    NAT_CALL(replay_v0(0x8038AE50u, "fe_track_snd_stop"), fe_track_snd_stop());
    name_object_release();
    tf_gfx_wait();
}

/* 0x8038A634: the light colour follows the venue colour while the unlock value is below 0x13: copied (snap) or eased by a tenth (signed division); its alpha is the lighting
 * level (scaled 192 / 3); with the second venue sound the light is attached to it. */
void fe_track_light(s32 snap)
{
    TrackLight *light = &track_light;
    s32 trans = old_unlock_trans[0].trans[4];
    const FogColor *venue;
    s32 r, g, b;
    Blit *sound;

    if (trans < 0x13) {
        old_trans_flag = track_index;
        trans = old_unlock_trans[0].trans[4];
    }
    venue = &NAT_AT(battle_state.fog, trans);
    r = venue->r;
    g = venue->g;
    b = venue->b;
    if (snap != 0) {
        light->color[0] = (u8)r;
        light->color[1] = (u8)g;
        light->color[2] = (u8)b;
    } else {
        s32 c0 = light->color[0], c1 = light->color[1], c2 = light->color[2];

        light->color[0] = (u8)(c0 + (r - c0) / 10);
        light->color[1] = (u8)(c1 + (g - c1) / 10);
        light->color[2] = (u8)(c2 + (b - c2) / 10);
    }
    light->alpha = (u8)(unk_8013F1D8 * LIGHT_ALPHA_SCALE / 3);
    if (fe_ovl.track_select_venue_sound_2 != 0) {
        sound = blit_of(fe_ovl.track_select_venue_sound_2);
        track_light_ref = light;
        light->clear[0] = 0;
        light->clear[1] = 0;
        light->clear[2] = 0;
        light->clear[3] = 0;
        sound->state = 0x7E00;
        blit_of(fe_ovl.track_select_venue_sound_2)->alpha = light->alpha;
        blit_of(fe_ovl.track_select_venue_sound_2)->image = nat_map_n64(&light->image);
        update_blit(blit_of(fe_ovl.track_select_venue_sound_2));
    }
}

/* the display list of the heading / venue model that is drawn with a mirrored view: texture setup, other modes, combine, then per vertex row n a vertex load and four double triangles, end of list */
static void venue_dl_write(GfxCmd *dl)
{
    s32 n = 0;
    s32 t1;
    s32 rows = fe_ovl.track_select_vertex_rows;

    cmd_set(dl, &n, 0xD7000000u, 0xFFFFFFFFu);      /* G_TEXTURE */
    cmd_set(dl, &n, 0xE7000000u, 0);                /* G_RDPPIPESYNC */
    cmd_set(dl, &n, 0xE200001Cu, 0xC8112230u);      /* G_SETOTHERMODE_L */
    cmd_set(dl, &n, 0xFCFFFFFFu, 0xFFFE7C38u);      /* G_SETCOMBINE */
    for (t1 = 0; t1 < rows;) {
        u32 vtx = nat_map_n64(track_vertex_block) + ((u32)(4 * t1) << 4);

        if (t1 + 1 == rows) {
            cmd_set(dl, &n, 0x01004008u, vtx);      /* G_VTX */
            cmd_set(dl, &n, 0x01004010u, nat_map_n64(track_vertex_block));
        } else {
            cmd_set(dl, &n, 0x01008010u, vtx);
        }
        cmd_set(dl, &n, 0x06020A00u, 0x0008000Au);  /* G_TRI2 */
        cmd_set(dl, &n, 0x06000806u, 0x000E0608u);
        cmd_set(dl, &n, 0x06060E04u, 0x000C040Eu);
        cmd_set(dl, &n, 0x06040C02u, 0x000A020Cu);
        rows = fe_ovl.track_select_vertex_rows;
        t1++;
    }
    cmd_set(dl, &n, 0xD7000002u, 0xFFFFFFFFu);      /* G_TEXTURE */
    cmd_set(dl, &n, 0xDF000000u, 0);                /* G_ENDDL */
}

/* 0x8038AEB0: the venue changed: the old sounds stopped, the venue's sound started (and the second sound when row 14 is offered); a track venue (0..5) copies its colour and vertex
 * arrays out of the overlay's data (vertex block 64 n + 64 bytes, display list block 40 n + 56) and, in mode 3 with the circuit's mirror flag or outside mode 3 with the mirror option, writes its
 * display list; the name object (or the heading's) gets scale 2, its tilt and the name position; venue 6..17 without a name object looks its name text up. The shown venue becomes the target. */
void fe_track_venue_load(void)
{
    s32 v;
    s32 vc;

    NAT_CALL(replay_v0(0x8038AE50u, "fe_track_snd_stop"), fe_track_snd_stop());
    v = track_index;
    if (v >= 0 && v < 0x13) {
        Blit *sound = new_blit(NAT_AT(track_venue_blit_owner, v), 0xB0, 0x20);
        u16 slot;

        fe_ovl.track_select_venue_sound = nat_map_n64(sound);
        sound->state = 0x7F00;
        update_blit(blit_of(fe_ovl.track_select_venue_sound));
        slot = blit_of(fe_ovl.track_select_venue_sound)->render_slot;
        NAT_AT(ui_sprites, slot).flags = (u8)(NAT_AT(ui_sprites, slot).flags | 1);
        if (row_ok(0xE) == 1) {
            sound = new_blit(nat_map_n64(track_screen_names), 0xB0, 0x20);
            fe_ovl.track_select_venue_sound_2 = nat_map_n64(sound);
            sound->state = 0x7E00;
            update_blit(blit_of(fe_ovl.track_select_venue_sound_2));
        }
    }
    vc = (s32)track_select_target_venue;
    if (vc >= 0 && vc < TRACK_VENUES) {
        fe_ovl_track_venues_t *heading = &fe_ovl_track_venues[VENUE_HEADING];

        if (heading->handle == -1)
            goto out;
        {
            u32 n = (u32)fe_ovl.track_select_vertex_rows;
            u8 *src = NAT_AT(track_vertex_src, vc);
            s32 mode;
            int emit;

            NAT_CALL(rom_memcpy(nat_map_n64(track_vertex_block), nat_map_n64(src), n * 64u + 0x40u), memcpy(track_vertex_block, src, n * 64u + 0x40u));
            n = (u32)fe_ovl.track_select_vertex_rows;
            src = NAT_AT(track_dl_src, track_select_target_venue);
            NAT_CALL(rom_memcpy(nat_map_n64(track_dl_block), nat_map_n64(src), n * 5u * 8u + 0x38u), memcpy(track_dl_block, src, n * 5u * 8u + 0x38u));
            mode = game_mode;
            if (mode == 3)
                emit = NAT_AT(circuit_schedule, circuit.race_index).mirror == 1;
            else
                emit = options.mirror_mode != 0;
            if (emit)
                venue_dl_write(track_venue_dl[DL_HEADING].dl);
        }
        m_scale(identity_matrix, heading->matrix, 2.0f);
        m_tilt_x(track_model_tilt, heading->matrix);
        heading->pos_x = track_name_pos[0];
        heading->pos_y = track_name_pos[1];
        heading->pos_z = track_name_pos[2];
        vc = (s32)track_select_target_venue;
    } else if (vc >= 6 && vc < 0x12) {
        if (fe_ovl.track_select_name_object == -1) {
            const u8 *name = NAT_AT(track_venue_name, vc);
            s32 record;
            s32 handle;

            NAT_CALL(record = res_record_find_by_name(nat_map_n64(name), 0, (u32)(s32)last_bank(), 1), record = pp_res_record_find_by_name(name, 0, last_bank(), 1));
            NAT_CALL(handle = sign_extend_call((u32)record, nat_map_n64(&track_name_xform), 0xFFFFFFFFu, 0), handle = pp_sign_extend_call((u32)record, nat_map_n64(&track_name_xform), -1, 0));
            fe_ovl.track_select_name_object = handle;
            m_scale(identity_matrix, track_name_xform.m, 2.0f);
            m_tilt_x(track_name_tilt, track_name_xform.m);
            track_name_xform.pos_x = track_name_pos[0];
            track_name_xform.pos_y = track_name_pos[1];
            track_name_xform.pos_z = track_name_pos[2];
            vc = (s32)track_select_target_venue;
        }
    }
out:
    fe_ovl_803B9A84.track_select_shown_venue = (u32)vc;
}

/* 0x8038B3EC: the venue model animation: the spin angle advances by the frame time (modulo its range). While the shown venue differs from the target the blend falls by 4 x frame time; below 0 it is 0
 * and the new venue is loaded (sounds stopped, name object released, gfx wait, fe_track_venue_load); else it rises to 1. The heading's position blends the shown venue's offset and the focus,
 * the name object takes it too; the models' scale, mirroring (mode 3 with the circuit's mirror flag, or a mode other than 3..6 with the mirror option) and angles follow the blend. */
void fe_track_venue_anim(void)
{
    fe_ovl_track_venues_t *heading = &fe_ovl_track_venues[VENUE_HEADING];
    f32 *name = track_name_xform.m;
    f32 *model = heading->matrix;
    const fe_ovl_track_venues_t *shown;
    u32 shown_venue;
    f32 blend;
    f32 inv;
    const f32 one = 1.0f;
    s32 mode;
    int mirrored;

    {
        f32 range = track_spin_range;
        f32 spin = fe_ovl.track_select_spin + (tick_dt * range) / 10.0f;

        fe_ovl.track_select_spin = spin;
        if (range < spin)
            fe_ovl.track_select_spin = spin - range;
    }
    shown_venue = fe_ovl_803B9A84.track_select_shown_venue;
    if (track_select_target_venue != shown_venue) {
        track_venue_blend = track_venue_blend - tick_dt * 4.0f;
        blend = track_venue_blend;
        if (blend < 0.0f) {
            track_venue_blend = 0.0f;
            NAT_CALL(replay_v0(0x8038AE50u, "fe_track_snd_stop"), fe_track_snd_stop());
            name_object_release();
            tf_gfx_wait();
            NAT_CALL(replay_v0(0x8038AEB0u, "fe_track_venue_load"), fe_track_venue_load());
            blend = track_venue_blend;
            shown_venue = fe_ovl_803B9A84.track_select_shown_venue;
        }
    } else {
        track_venue_blend = track_venue_blend + tick_dt * 4.0f;
        blend = track_venue_blend;
        if (one < blend) {
            track_venue_blend = one;
            blend = track_venue_blend;
        }
    }
    shown = &NAT_AT(fe_ovl_track_venues, shown_venue);
    inv = one - blend;
    {
        f32 o0 = track_venue_origin[0], o1 = track_venue_origin[1], o2 = track_venue_origin[2];
        f32 px, py, pz;
        f32 sc;

        px = (o0 + shown->x_off) * inv + track_venue_focus[0] * blend;
        py = (o1 + shown->y_off) * inv + track_venue_focus[1] * blend;
        pz = o2 * inv + track_venue_focus[2] * blend;
        heading->pos_x = px;
        heading->pos_y = py;
        heading->pos_z = pz;
        track_name_xform.pos_x = px;
        track_name_xform.pos_y = py;
        track_name_xform.pos_z = pz;
        sc = shown->scale * inv + blend * shown->scale_target;
        m_scale(identity_matrix, name, sc);
    }
    {
        f32 sc;

        shown = &NAT_AT(fe_ovl_track_venues, fe_ovl_803B9A84.track_select_shown_venue);
        blend = track_venue_blend;
        inv = one - blend;
        sc = shown->scale * inv + blend * shown->scale_target;
        m_scale(identity_matrix, model, sc);
    }
    mode = game_mode;
    if (mode == 3 && NAT_AT(circuit_schedule, circuit.race_index).mirror == 1)
        mirrored = 1;
    else if (mode == 3 || mode == 4 || mode == 6 || mode == 5)
        mirrored = 0;
    else
        mirrored = options.mirror_mode != 0;
    if (mirrored) {
        m_scale_rows(name, -1.0f, one, one);
        m_scale_rows(model, -1.0f, one, one);
    }
    {
        f32 spin;

        shown = &NAT_AT(fe_ovl_track_venues, fe_ovl_803B9A84.track_select_shown_venue);
        blend = track_venue_blend;
        inv = one - blend;
        spin = fe_ovl.track_select_spin;
        m_rows_rotate_y(shown->angle * inv + spin * blend, name);
    }
    blend = track_venue_blend;
    inv = one - blend;
    m_tilt_x(track_blend_tilt_in * blend + inv * track_blend_tilt_out, name);
    {
        f32 spin;

        shown = &NAT_AT(fe_ovl_track_venues, fe_ovl_803B9A84.track_select_shown_venue);
        blend = track_venue_blend;
        inv = one - blend;
        spin = fe_ovl.track_select_spin;
        m_rows_rotate_y(shown->angle * inv + spin * blend, model);
    }
    blend = track_venue_blend;
    inv = one - blend;
    m_tilt_x(track_blend_tilt_in * blend + inv * track_blend_tilt_out, model);
}

/* the dimmed colour of the heading / current track's vertices: bits of the venue number + 1 pick the full or the 3x dimmed channel */
static u8 vertex_channel(s32 venue_bits, s32 bit, s32 dim)
{
    return (u8)((venue_bits & bit) ? 0xFF - dim : 0xFF - dim * 3);
}

/* 0x8038A820: the venue models of the list. Per venue record with a handle: its matrix (scale, tilt, minus its angle) and position (the draw offset + its offsets; the current venue scaled up).
 * The tracks (0..5) and the heading (record 19, as 6) with a vertex block recolour the vertices: per vertex row j a phase row (n x phase -/+ j, mirrored by the track-variant option, truncated and wrapped into
 * 0..n-1, x 2) dims the current venue's colour (0xFF - a or 0xFF - 3a, a <= 0x40), other tracks take 0x7F / 0x1F per bit of the number + 1; the last row's colour word is -1 first; every vertex pair
 * from the third (bit 2 of the index) is 0x000000FF; the four (last row eight) vertices take the bytes 2, 1, 0, 3 of the word. Then the phase advances by frame time / 5, modulo 1. */
void fe_track_venue_draw(void)
{
    const f32 tilt = track_venue_tilt;
    const f32 current_scale = track_venue_current_scale;
    u8 colour[4];
    s32 v0;

    if (track_select_models_built == 0)
        return;
    memset(colour, 0, sizeof colour);
    NAT_LOAD_BYTES(NAT_FRAME_ADDR(0x60, 0x4C), colour, 4);
    for (v0 = 0; v0 < 0x14; v0++) {
        fe_ovl_track_venues_t *rec = &fe_ovl_track_venues[v0];
        s32 t5;
        const TrackVenueDl *models;
        s32 rows, last, t0;

        if (rec->handle == -1)
            continue;
        if (v0 < 0x13) {
            m_scale(identity_matrix, rec->matrix, rec->scale);
            m_tilt_x(tilt, rec->matrix);
            m_turn_z(-rec->angle, rec->matrix);
            rec->pos_z = track_venue_draw_offset[2];
            rec->pos_x = track_venue_draw_offset[0] + rec->x_off;
            rec->pos_y = track_venue_draw_offset[1] + rec->y_off;
            if (v0 == track_index) {
                f32 a, b, c;

                m_scale(rec->matrix, rec->matrix, current_scale);
                a = rec->pos_x;
                b = rec->pos_y;
                c = rec->pos_z;
                rec->pos_x = a * current_scale;
                rec->pos_y = b * current_scale;
                rec->pos_z = c * current_scale;
            }
        }
        t5 = v0 == VENUE_HEADING ? DL_HEADING : v0;
        if (v0 >= TRACK_VENUES && v0 != VENUE_HEADING)
            continue;
        models = &NAT_AT(track_venue_dl, t5);
        if (models->dl == NULL)
            continue;
        rows = fe_ovl.track_select_vertex_rows;
        if (rows <= 0)
            continue;
        last = rows - 1;
        for (t0 = 0; t0 < rows; t0++) {
            f32 phase = (f32)rows * fe_ovl.track_select_phase;
            s32 variant = options.track_variant;
            s32 track = track_index;
            s32 a0 = variant == 0 ? pp_f2i_s32(phase - (f32)t0) : pp_f2i_s32(phase + (f32)t0);
            s32 lim, a1;

            if (a0 < 0)
                a0 += rows;
            if (last < a0)
                a0 -= rows;
            a0 = a0 << 1;
            if (t5 != track && t5 < 6) {
                s32 bits = t5 + 1;

                colour[0] = (bits & 1) ? 0x7F : 0x1F;
                colour[1] = (bits & 2) ? 0x7F : 0x1F;
                colour[2] = (bits & 4) ? 0x7F : 0x1F;
            } else {
                s32 bits = t5 < 6 ? track + 1 : (s32)fe_ovl_803B9A84.track_select_shown_venue + 1;

                if (!(a0 < 0x40))
                    a0 = 0x40;
                colour[0] = vertex_channel(bits, 1, a0);
                colour[1] = vertex_channel(bits, 2, a0);
                colour[2] = vertex_channel(bits, 4, a0);
            }
            if (t0 == last) {
                colour[0] = 0xFF;
                colour[1] = 0xFF;
                colour[2] = 0xFF;
                colour[3] = 0xFF;
            }
            lim = t0 == last ? 8 : 4;
            a1 = 0;
            do {
                VtxRec *vtx = vtx_at(models->verts, 4 * t0 + a1);

                if (a1 & 2) {
                    colour[0] = 0;
                    colour[1] = 0;
                    colour[2] = 0;
                    colour[3] = 0xFF;
                }
                vtx->color[0] = colour[2];
                vtx->color[1] = colour[1];
                vtx->color[2] = colour[0];
                vtx->color[3] = colour[3];
                a1++;
                rows = fe_ovl.track_select_vertex_rows;
                last = rows - 1;
                lim = t0 == last ? 8 : 4;
            } while (a1 < lim);
        }
    }
    {
        const f32 one = 1.0f;
        f32 phase;

        fe_ovl.track_select_phase = fe_ovl.track_select_phase + tick_dt / 5.0f;
        phase = fe_ovl.track_select_phase;
        while (one < phase) {
            fe_ovl.track_select_phase = phase - one;
            phase = fe_ovl.track_select_phase;
        }
    }
}

/* a row text's resource found and set as the texture of its scene node (the text of the lit / dim style); the texture is passed on by its address word (scene_node_tex_set has not taken a pointer yet) */
static void row_text_set(u32 handle, const u8 *name)
{
    s16 out;
    u32 tex;

    NAT_CALL(tex = (u32)MBOX_FindTexture_Err(nat_map_n64(name), NAT_FRAME_ADDR(0x78, 0x4A), 0, (u32)(s32)last_bank(), 1),
             tex = nat_map_n64(pp_MBOX_FindTexture_Err((const char *)name, &out, 0, last_bank(), 1)));
    NAT_CALL(scene_node_tex_set((s32)(s16)handle, tex, 0xFFFFFFFFu), pp_scene_node_tex_set((s16)handle, (s32)tex, -1));
}

static void row_node_hide(u32 handle)
{
    NAT_CALL(scene_node_hide(handle, 0, 0xF), (scene_node_hide)((s32)handle, 0, 0xF));
}

static void row_node_show(u32 handle)
{
    NAT_CALL(scene_node_show(handle, 0, 0xF), (scene_node_show)((s32)handle, 0, 0xF));
}

static void row_node_colour(u32 handle, u32 *colour)
{
    NAT_STAGE_U32V(NAT_FRAME_ADDR(0x78, 0x44), colour, 1);
    NAT_CALL(scene_node_color_set((s32)(s16)handle, NAT_FRAME_ADDR(0x78, 0x44)), (scene_node_color_set)((s16)handle, colour));
}

/* the speed a position follows its target at: 6 x the distance, but at least 180 x scale and at most 540 x scale (kept when already faster); the clamps as the original's compares */
static f32 follow_speed(f32 speed, f32 distance, f32 scale)
{
    if (speed < (distance * 60.0f) / 10.0f) {
        f32 high = 540.0f * scale, low = 180.0f * scale;

        speed = (distance * 60.0f) / 10.0f;
        if (!(speed < high))
            speed = high;
        if (!(low < speed))
            speed = low;
    }
    return speed;
}

/* 0x8038BBB4: the row list animation, only while the list is shown. The list's y follows the cursor (window y_high .. y_low, pitch x scale); its origin is placed by perspective and follows its y at the
 * speed above unless snapping; the spin advances and its transform is scaled and tilted. Per row k (0..20; record k, its second text record 21 + k): the highlight eases to the maximum on the
 * cursor row's kind, else to 0 (snaps while snapping); the second highlight is 0 in mode 3 unless the circuit is 0 and k is 0x14, and on row 2 in mode 2; the row's position (x, y following at
 * its speed unless snapping, z), the second text 50 x scale to the right, the matrices, the texture of each text (lit when its highlight exceeds the tilt), the alpha fading over pitch x scale at the
 * window's edges (0 outside, or when the row is not offered), the colour with that alpha, hidden or shown with its second text. The row speed is 0 when nothing moved; snapping ends. */
void fe_track_rows(void)
{
    u8 settled = 1;
    u32 colour = track_text_color;
    f32 y_list;
    f32 old[3];
    f32 scale;
    f32 y_row;
    const f32 zero = 0.0f;
    const f32 tilt = track_list_tilt;
    const f32 hi_max = track_highlight_max;
    s32 k;

    if (track_objects_ready == 0)
        return;
    {
        f32 span_rows = (f32)(track_row_count - 1);
        f32 y_high = track_list_y_high, y_low = track_list_y_low;
        f32 pitch = fe_ovl.track_select_row_pitch;
        f32 row_scale = fe_ovl.track_select_row_scale;
        f32 span = y_high - y_low;

        if (span < (span_rows * pitch) * row_scale)
            y_list = y_high - ((f32)track_row_cursor * span) / span_rows;
        else
            y_list = y_high - ((f32)track_row_cursor * pitch) * row_scale;
    }
    NAT_CALL(rom_memcpy(NAT_FRAME_ADDR(0x78, 0x5C), nat_map_n64(&fe_ovl_track_rows[43].x), 0xC),
             (old[0] = fe_ovl_track_rows[43].x, old[1] = fe_ovl_track_rows[43].y, old[2] = fe_ovl_track_rows[43].z),
             nat_local_f32v(NAT_FRAME_ADDR(0x78, 0x5C), old, 3));
    {
        f32 range = track_list_spin_range;
        f32 spin;

        fe_ovl_track_rows[43].highlight = fe_ovl_track_rows[43].highlight + range * tick_dt;
        spin = fe_ovl_track_rows[43].highlight;
        if (range < spin)
            fe_ovl_track_rows[43].highlight = spin - range;
    }
    {
        f32 depth = track_list_depth, row_depth = track_row_depth, x = track_list_x;
        f32 sx = x * depth;
        f32 sy;

        scale = fe_ovl.track_select_row_scale;
        fe_ovl_track_rows[43].z = depth;
        sy = y_list * depth;
        fe_ovl_track_rows[43].x = sx / row_depth + -180.0f * scale;
        fe_ovl_track_rows[43].y = sy / row_depth;
    }
    if (fe_ovl.track_select_snap_rows == 0) {
        f32 y_old = old[1], y_goal = fe_ovl_track_rows[43].y, speed = fe_ovl_803B9A84.track_select_list_speed;
        f32 distance = fabsf(y_goal - y_old);

        speed = follow_speed(speed, distance, scale);
        if (y_old + speed * tick_dt < y_goal) {
            fe_ovl_track_rows[43].y = y_old + speed * tick_dt;
            fe_ovl_803B9A84.track_select_list_speed = speed;
        } else if (y_goal < y_old - speed * tick_dt) {
            fe_ovl_track_rows[43].y = y_old - speed * tick_dt;
            fe_ovl_803B9A84.track_select_list_speed = speed;
        } else {
            fe_ovl_803B9A84.track_select_list_speed = 180.0f * scale;
        }
    }
    m_scale(identity_matrix, fe_ovl_track_rows[43].matrix, scale * track_list_scale);
    m_turn_z(fe_ovl_track_rows[43].highlight, fe_ovl_track_rows[43].matrix);
    m_tilt_x(tilt, fe_ovl_track_rows[43].matrix);
    y_row = ((f32)track_row_cursor * fe_ovl.track_select_row_pitch) * fe_ovl.track_select_row_scale + y_list;
    for (k = 0; k != ROW_COUNT; k++) {
        fe_ovl_track_rows_t *row = &fe_ovl_track_rows[k];
        fe_ovl_track_rows_t *row2 = &fe_ovl_track_rows[ROW_COUNT + k];
        s32 mode;
        int clear;
        f32 x0;

        if (k == NAT_AT(fe_ovl_track_select, track_row_cursor).row_kind) {
            f32 g = row->highlight;

            if (g < hi_max) {
                row->highlight = g + track_highlight_rise * tick_dt;
                g = row->highlight;
            }
            if (hi_max < g)
                row->highlight = hi_max;
            if (fe_ovl.track_select_snap_rows != 0)
                row->highlight = hi_max;
        } else {
            f32 g = row->highlight;

            if (zero < g) {
                row->highlight = g - track_highlight_fall * tick_dt;
                g = row->highlight;
            }
            if (g < zero)
                row->highlight = zero;
            if (fe_ovl.track_select_snap_rows != 0)
                row->highlight = zero;
        }
        mode = game_mode;
        if (mode == 3)
            clear = circuit.race_index != 0 || k != 0x14;
        else
            clear = mode == 2 && k == 2;
        if (clear)
            row2->highlight = zero;
        else
            row2->highlight = row->highlight;
        NAT_CALL(rom_memcpy(NAT_FRAME_ADDR(0x78, 0x5C), nat_map_n64(&row->x), 0xC),
                 (old[0] = row->x, old[1] = row->y, old[2] = row->z),
                 nat_local_f32v(NAT_FRAME_ADDR(0x78, 0x5C), old, 3));
        x0 = track_list_x;
        scale = fe_ovl.track_select_row_scale;
        row->y = y_row;
        row->x = -155.0f * scale + x0;
        row->z = track_row_depth;
        if (fe_ovl.track_select_snap_rows == 0) {
            f32 y_old = old[1], y_goal = row->y, speed = fe_ovl_803B9A84.track_select_row_speed;
            f32 distance = fabsf(y_goal - y_old);

            speed = follow_speed(speed, distance, scale);
            if (y_old + speed * tick_dt < y_goal) {
                settled = 0;
                row->y = y_old + speed * tick_dt;
                fe_ovl_803B9A84.track_select_row_speed = speed;
            } else {
                fe_ovl_803B9A84.track_select_row_speed = speed;
                if (y_goal < y_old - speed * tick_dt) {
                    settled = 0;
                    row->y = y_old - speed * tick_dt;
                    fe_ovl_803B9A84.track_select_row_speed = speed;
                }
            }
        }
        {
            f32 y = row->y, x = 50.0f * scale, z = row->z;

            row2->y = y;
            row2->z = z;
            row2->x = x + x0;
            m_scale(identity_matrix, row->matrix, scale);
        }
        m_scale(identity_matrix, row2->matrix, fe_ovl.track_select_row_scale);
        m_tilt_x(row->highlight - tilt, row->matrix);
        m_tilt_x(row2->highlight - tilt, row2->matrix);
        row_text_set(row->handle, tilt < row->highlight ? track_text_name_lit : track_text_name_dim);
        row_text_set(row2->handle, tilt < row2->highlight ? track_text2_name_lit : track_text2_name_dim);
        {
            f32 y_high = track_list_y_high;
            f32 fade = fe_ovl.track_select_row_pitch * fe_ovl.track_select_row_scale;
            f32 y = row->y;
            u8 alpha;

            if (y_high + fade < y) {
                alpha = 0;
            } else {
                f32 y_low = track_list_y_low;

                if (y < y_low - fade)
                    alpha = 0;
                else if (y_high < y)
                    alpha = pp_f2i_u8(255.0f - ((y - y_high) * 255.0f) / fade);
                else if (y < y_low)
                    alpha = pp_f2i_u8(255.0f - ((y_low - y) * 255.0f) / fade);
                else
                    alpha = 0xFF;
            }
            row->alpha = alpha;
        }
        if (row_ok(k) == 0)
            row->alpha = 0;
        {
            u8 alpha = row->alpha;

            row2->alpha = alpha;
            colour = (colour & ~0xFFu) | alpha;
        }
        row_node_colour(row->handle, &colour);
        row_node_colour(row2->handle, &colour);
        if (row_ok(k) == 0) {
            row_node_hide(row->handle);
            row_node_hide(row2->handle);
            continue;
        }
        if (row->alpha == 0) {
            row_node_hide(row->handle);
            row_node_hide(row2->handle);
        } else {
            row_node_show(row->handle);
            row_node_show(row2->handle);
        }
        y_row = y_row - fe_ovl.track_select_row_pitch * fe_ovl.track_select_row_scale;
    }
    if (settled == 1)
        fe_ovl_803B9A84.track_select_row_speed = zero;
    fe_ovl.track_select_snap_rows = 0;
}

/* 0x8038C5EC: the per-frame update of the SELECT TRACK screen (called every frame by the screen's state function): the row list; the row-kind table rebuilt (count 0, every row 0..20 that
 * fe_track_row_ok offers appended); the sky angle turns (30 x dt: down when exactly one of the two mirror flags is set, else up, each modulo its range); the carousel records (slot = (j - index) mod count; a
 * slot change moves x by 100 (down when it is the next slot's); x_home and x slide by (x - x_home) / 10 x 30 dt, wrapped into +-50 count); the camera's y eases a tenth x 30 dt toward the current venue's camera
 * y - 5; the sky transform (identity, turned by the sky angle, rows scaled 2, 1, 2.5) is built for the callees and not kept. */
void fe_track_frame(void)
{
    s32 a2;
    f32 step;
    const fe_ovl_track_carousel_t *current;
    s32 n;
    f32 slide;

    NAT_CALL(replay_v0(0x8038BBB4u, "fe_track_rows"), fe_track_rows());
    track_row_count = 0;
    for (a2 = 0; a2 < ROW_COUNT; a2++) {
        if (row_ok(a2) != 0) {
            s32 c = track_row_count;

            NAT_AT(fe_ovl_track_select, c).row_kind = (s16)a2;
            track_row_count = (s16)(c + 1);
        }
    }
    step = tick_dt * 30.0f;
    {
        int dec = hhigh != 0 ? mirror_b.unk_0_0 == 0 : mirror_b.unk_0_0 != 0;

        if (dec) {
            f32 sky = fe_ovl.track_select_sky_angle - track_sky_down_speed * step;

            fe_ovl.track_select_sky_angle = sky;
            if (sky < 0.0f)
                fe_ovl.track_select_sky_angle = sky + track_sky_down_wrap;
        } else {
            f32 wrap = track_sky_up_wrap;
            f32 sky = fe_ovl.track_select_sky_angle + track_sky_up_speed * step;

            fe_ovl.track_select_sky_angle = sky;
            if (wrap <= sky)
                fe_ovl.track_select_sky_angle = sky - wrap;
        }
    }
    current = &NAT_AT(fe_ovl_track_carousel, track_carousel_index);
    slide = ((current->x - current->x_home) / 10.0f) * step;
    n = track_carousel_count;
    if (n > 0) {
        s32 j;
        s32 a3 = -(s32)track_carousel_index;

        for (j = 0; j < n; j++, a3++) {
            fe_ovl_track_carousel_t *rec = &NAT_AT(fe_ovl_track_carousel, j);
            s32 v1 = a3 < 0 ? a3 + n : a3;
            s32 a0 = (s8)rec->slot;

            if (v1 != a0) {
                s32 prev = v1 - 1 < 0 ? n - 1 : v1 - 1;

                if (prev == a0)
                    rec->x = rec->x - 100.0f;
                else
                    rec->x = rec->x + 100.0f;
                rec->slot = (u8)v1;
            }
            if (!(slide == 0.0f)) {
                s32 w = n * 100;
                f32 f2;
                s32 h;

                rec->x_home = rec->x_home + slide;
                f2 = rec->x_home;
                h = w / 2;
                if (f2 < (f32)-h) {
                    f32 x = rec->x, span = (f32)w;

                    rec->x_home = f2 + span;
                    rec->x = x + span;
                } else if ((f32)h < f2) {
                    f32 x = rec->x, span = (f32)w;

                    rec->x_home = f2 - span;
                    rec->x = x - span;
                }
            }
        }
    }
    {
        s32 venue = (s8)current->venue;
        f32 camera_y = NAT_AT(track_venue_camera_y, venue);
        f32 y = track_camera_y;

        track_camera_y = y + (((camera_y - 5.0f) - y) / 10.0f) * step;
    }
    /* the sky transform, built in the original's frame and not used afterwards */
    NAT_CALL((mat3_copy(0x8011418Cu, NAT_FRAME_ADDR(0xB0, 0x5C)),
              mat3_rotate_y(fe_ovl.track_select_sky_angle, NAT_FRAME_ADDR(0xB0, 0x5C)),
              mat3_scale_rows(NAT_FRAME_ADDR(0xB0, 0x5C), NAT_FRAME_ADDR(0xB0, 0x5C), 2.0f, 1.0f, 2.5f)),
             (void)0);
}

#define RET0 PPRet r; memset(&r, 0, sizeof r)
static PPRet t_frame(const PPArg *a) { RET0; (void)a; fe_track_frame(); return r; }
static PPRet t_rows(const PPArg *a) { RET0; (void)a; fe_track_rows(); return r; }
static PPRet t_snd_stop(const PPArg *a) { RET0; (void)a; fe_track_snd_stop(); return r; }
static PPRet t_snd_release(const PPArg *a) { RET0; (void)a; fe_track_snd_release(); return r; }
static PPRet t_venue_load(const PPArg *a) { RET0; (void)a; fe_track_venue_load(); return r; }
static PPRet t_venue_anim(const PPArg *a) { RET0; (void)a; fe_track_venue_anim(); return r; }
static PPRet t_venue_draw(const PPArg *a) { RET0; (void)a; fe_track_venue_draw(); return r; }
static PPRet t_light(const PPArg *a) { RET0; fe_track_light((s32)a[0].v.i); return r; }
static const PPPortInfo tf_8038C5EC = { "fe_track_frame", 0x8038C5ECu, "", 'v', 32, t_frame, 'A' };
static const PPPortInfo tf_8038BBB4 = { "fe_track_rows", 0x8038BBB4u, "", 'v', 32, t_rows, 'A' };
static const PPPortInfo tf_8038AE50 = { "fe_track_snd_stop", 0x8038AE50u, "", 'v', 32, t_snd_stop, 'A' };
static const PPPortInfo tf_8038B388 = { "fe_track_snd_release", 0x8038B388u, "", 'v', 32, t_snd_release, 'A' };
static const PPPortInfo tf_8038AEB0 = { "fe_track_venue_load", 0x8038AEB0u, "", 'v', 32, t_venue_load, 'A' };
static const PPPortInfo tf_8038B3EC = { "fe_track_venue_anim", 0x8038B3ECu, "", 'v', 32, t_venue_anim, 'A' };
static const PPPortInfo tf_8038A820 = { "fe_track_venue_draw", 0x8038A820u, "", 'v', 32, t_venue_draw, 'A' };
static const PPPortInfo tf_8038A634 = { "fe_track_light", 0x8038A634u, "i", 'v', 32, t_light, 'A' };
const PPPortInfo *const fe10_trackframe_entries[] = {
    &tf_8038C5EC, &tf_8038BBB4, &tf_8038AE50, &tf_8038B388, &tf_8038AEB0, &tf_8038B3EC, &tf_8038A820, &tf_8038A634, NULL
};

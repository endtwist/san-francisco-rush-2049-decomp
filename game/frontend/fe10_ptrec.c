/*
 * fe10_ptrec — the RECORDS and TOTALS screen (front-end state 0x2000).
 *
 * fe_rec_screen is the per-frame handler: it runs the set-up (fe_rec_setup), reads the pad, moves between pages and rows (fe_rec_page, fe_rec_rows, fe_rec_page_kind), handles the records input including delete
 * (profile_progress_erase) and the profile check, counts the notes on the pak (fe_rec_pak_counts), draws (fe_rec_draw, fe_rec_records_draw) and leaves (fe_rec_leave).
 *
 * ROM: 0x80394058 (1292 bytes)  fe_rec_screen
 * ROM: 0x80393B3C (1308 bytes)  fe_rec_setup
 * ROM: 0x8039338C (1960 bytes)  fe_rec_records_input
 * ROM: 0x803932E4 (168 bytes)  fe_rec_leave
 * ROM: 0x803931C0 (276 bytes)  fe_rec_page
 * ROM: 0x803930B8 (264 bytes)  fe_rec_pak_counts
 * ROM: 0x80393004 (180 bytes)  fe_rec_rows
 * ROM: 0x80392F28 (220 bytes)  fe_rec_page_kind
 * ROM: 0x803923B0 (2936 bytes)  fe_rec_draw
 * ROM: 0x803915E8 (3528 bytes)  fe_rec_records_draw
 *
 * Native: the screen's rows are records_rows (ScreenRow: the row kind, the scene node, the tilt angle, the node's matrix and position, the alpha), the row flags are
 * records_row_enabled / records_row_visible and records_totals_enabled / records_totals_visible, the note list is the pak list (ghost_refs_a is its head; a note is a
 * PakNoteHandle), and every constant the screen reads from the overlay's data is a named global of the model (records_*). The scene-node, matrix, sound and text callees are
 * called directly; the profile and pak callees that take a note or slot record as an address (profile_load, profile_progress_erase, stats_totals_accumulate,
 * records_merge_player, pak_note_image_release), the box and multi-blit creation (ui_box_create, NewMultiBlit: ids and a ROM descriptor table) and scene_node_create (through
 * sign_extend_call) stay registry calls with the address of the native object. The colour words and the texture-id out words are locals.
 */
#include "runtime/pp_rt.h"
#include <math.h>
#include <string.h>
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "native/nat_str.h"
#include "rom_calls.h"
#undef records_merge_player
#undef stats_totals_accumulate
void pp_pak_note_image_release(PakImageObj *obj);
void records_merge_player(const ProfileRef *handle);
s32 pp_profile_load(ProfileRef *h);
s32 pp_profile_progress_erase(ProfileRef *arg0);
void stats_totals_accumulate(const ProfileRef *handle);
void pp_ui_box_release(arr_80116DE4_t *box);   /* audio/ui_box_release.c */

/* the callees that have a native function: rom_calls.h names every ROM function as a registry macro, these are called directly */
#undef scene_node_show
#undef scene_node_hide
#undef mat3_scale
#undef mat3_tilt_x
#undef mat3_turn_z
#undef RemoveBlit
#undef records_tables_clear
void scene_node_show(s32 node, s32 mode, u32 views);
void scene_node_hide(s32 node, s32 mode, u32 views);
void scene_node_color_set(s16 index, const u32 *color);
void scene_node_release_one(s16 index);
void mat3_scale(const f32 (*src)[3], f32 (*dst)[3], f32 scale);
void mat3_tilt_x(f32 angle, f32 (*uv)[3]);
void mat3_turn_z(f32 angle, f32 (*uv)[3]);
void RemoveBlit(Blit *blit);
void records_tables_clear(void);
void pp_scene_node_tex_set(s16 node_index, s32 value, s32 word);
void *pp_MBOX_FindTexture_Err(const char *name, s16 *out, s8 lo, s8 hi, s32 err);
s32 pp_res_record_find_by_name(const u8 *name, s8 first, s8 last, s8 complain);
s32 pp_sign_extend_call(u32 value, u32 data, s32 index, u32 flags);
void pp_menu_input_sound_leftright(s32 arg0);
void pp_menu_input_sound_updown(s32 arg0);
void pp_menu_input_sound_play(s32 arg0);
void pp_set_next_game_state(s32 arg0);
void pp_view_frame_quads_create(void);
void pp_view_frame_quads_free(void);
void pp_view_records_reset_all(void);
void pp_pak_file_active_set(PakNoteHandle *handle, s32 active);
s8 pp_pak_enabled_get(s32 port);
s8 pp_pak_state_byte5_get(s32 port);
s8 pp_pak_state_byte6_get(s32 port);
u8 *pp_text_strcpy(u8 *destination, const u8 *source);

void fe_rec_screen(void);
void fe_rec_setup(void);
void fe_rec_records_input(void);
void fe_rec_leave(void);
void fe_rec_page(s32 a0);
void fe_rec_pak_counts(void);
void fe_rec_rows(void);
void fe_rec_page_kind(void);
void fe_rec_draw(void);
void fe_rec_records_draw(void);

/* the rows of the records_rows table by their role */
enum {
    ROW_PAGE_FIRST = 0,        /* rows 0..10: the records page's rows (the notes' rows are 3..10) */
    ROW_PAGE_COUNT = 11,
    ROW_TOTALS_FIRST = 11,     /* rows 11, 12: the two totals rows */
    ROW_DIALOG = 12,           /* the records page's dialog row */
    ROW_CONFIRM = 13,          /* the confirm marker of the selected record row */
    ROW_VALUE_RECORDS = 14,    /* the value row beside the controller row of the records page */
    ROW_TOTALS_VALUE_A = 15,   /* the value rows beside the two totals rows */
    ROW_TOTALS_VALUE_B = 16,
    ROW_TITLE = 17,            /* the heading and its tabs */
    ROW_HEADING = 18,
    ROW_LABEL_A = 19,
    ROW_LABEL_B = 20,
    ROW_LABEL_C = 21,
    ROW_LABEL_D = 22,
    ROW_COUNT = 23
};
#define NO_NODE (-1)
#define MULTIBLIT_RECORDS 0x803B6504u   /* the overlay's descriptor table of the screen's frame blit (ROM data; NewMultiBlit reads it from the image) */
#define SOUND_ROW_KINDS 0x42000u   /* the scene-node flags of the rows whose kind is one of the selectable ones */

/* ---- shared pieces ------------------------------------------------------------------------------- */
static ScreenRow *row_at(s32 i) { return &NAT_AT(records_rows, i); }
static s16 node_of(const ScreenRow *r) { return (s16)r->node; }

/* the identity matrix (the ROM's c_identity: 1 0 0 / 0 1 0 / 0 0 1) */
static const f32 identity[3][3] = { { 1.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f }, { 0.0f, 0.0f, 1.0f } };

/* the identity matrix into a row's matrix */
static void identity_set(f32 *mat) { memcpy(mat, identity, sizeof identity); }
static f32 (*mat_rows(f32 *mat))[3] { return (f32 (*)[3])mat; }
static const f32 (*identity_rows(void))[3] { return identity; }

static s32 lang_index(void) { return (s8)(lang.unk_0_0 - 1); }

/* a texture of the loaded banks by its name; the id goes to a local */
static void *texture_find(const u8 *name)
{
    s16 id;

    return pp_MBOX_FindTexture_Err((const char *)name, &id, 0, (s8)lang_index(), 1);
}
static void node_texture_set(const ScreenRow *r, const void *texture)
{
    pp_scene_node_tex_set(node_of(r), (s32)(texture ? nat_map_n64(texture) : 0), -1);
}

/* IDO float -> unsigned (truncate) stored as a byte */
static u8 f2a(f32 v) { return pp_f2i_u8(v); }

/* the alpha of a row at y: hidden outside [top - h, bot + h] (h = row height x scale), a 255 ramp over one row height at each edge */
static void alpha_of(ScreenRow *r, f32 y)
{
    f32 top = ytop;
    f32 h = rowh * scale_3B64E8;
    f32 bot;

    if (top + h < y) {
        r->alpha = 0;
        return;
    }
    bot = ybot;
    if (y < bot - h) {
        r->alpha = 0;
        return;
    }
    if (top < y) {
        r->alpha = f2a(255.0f - ((y - top) * 255.0f) / h);
        return;
    }
    if (y < bot) {
        r->alpha = f2a(255.0f - ((bot - y) * 255.0f) / h);
        return;
    }
    r->alpha = 0xFF;
}

/* the speed follows |cur - y| x 60 (x scale: the title, not the rows) / 10, clamped to [180, 540] x scale */
static f32 speed_follow(f32 *speed, f32 d, f32 sc, int scaled)
{
    f32 f2 = *speed;
    f32 f12 = fabsf(d);
    f32 m = scaled ? ((f12 * 60.0f) * sc) / 10.0f : (f12 * 60.0f) / 10.0f;

    if (f2 < m) {
        f32 hi = 540.0f * sc, lo = 180.0f * sc;

        *speed = m;
        f2 = *speed;
        if (f2 < hi)
            *speed = f2;
        else
            *speed = hi;
        f2 = *speed;
        if (lo < f2)
            *speed = f2;
        else
            *speed = lo;
        f2 = *speed;
    }
    return f2;
}

/* the heading's y moves to `target` at the title speed (else: speed = 180 x scale) */
static void title_follow(f32 target, f32 sc)
{
    ScreenRow *title = row_at(ROW_HEADING);
    f32 y = title->pos[1];
    f32 f2 = speed_follow(&vhdr, y - target, sc, 1);

    if (target + f2 * tick_dt < y) {
        title->pos[1] = target + f2 * tick_dt;
        return;
    }
    if (y < target - f2 * tick_dt) {
        title->pos[1] = target - f2 * tick_dt;
        return;
    }
    vhdr = 180.0f * sc;
}

/* a row's y moves to `target` at the row speed; returns 1 when it moved */
static int row_follow(ScreenRow *r, f32 target, f32 sc)
{
    f32 y = r->pos[1];
    f32 f2 = speed_follow(&vrow, y - target, sc, 0);

    if (target + f2 * tick_dt < y) {
        r->pos[1] = target + f2 * tick_dt;
        return 1;
    }
    if (y < target - f2 * tick_dt) {
        r->pos[1] = target - f2 * tick_dt;
        return 1;
    }
    return 0;
}

/* the tilt angle moves towards lim (up when up != 0) by step x dt; snap: lim at once */
static void tilt_to(f32 *angle, int up, f32 lim, f32 step)
{
    f32 f0 = *angle;

    if (up) {
        if (f0 < lim) {
            *angle = f0 + step * tick_dt;
            f0 = *angle;
        }
        if (lim < f0)
            *angle = lim;
    } else {
        if (lim < f0) {
            *angle = f0 - step * tick_dt;
            f0 = *angle;
        }
        if (f0 < lim)
            *angle = lim;
    }
    if ((s32)snap_3BA7D4 != 0)
        *angle = lim;
}

/* model shown or hidden */
static void node_show(s32 node, int on)
{
    if (on)
        scene_node_show(node, 0, 15);
    else
        scene_node_hide(node, 1, 15);
}

/* a note node of the pak list; the list head is ghost_refs_a (first / last) */
static PakNoteHandle *note_first(void) { return (PakNoteHandle *)ghost_refs_a.first; }
static PakNoteHandle *note_last(void) { return (PakNoteHandle *)ghost_refs_a.last; }
static PakNoteHandle *note_selected(void) { return (PakNoteHandle *)note; }
static void note_select(PakNoteHandle *n) { note = n; }

/* the controller (pak port) a note node belongs to */
static s32 note_port(const PakNoteHandle *n)
{
    const PakNoteHandle *file = (const PakNoteHandle *)nat_map_host(n->note->func);

    return file->note->port;
}
/* the neighbour of a note in the list: previous (backwards) or next */
static PakNoteHandle *note_link(const PakNoteHandle *n, int backwards) { return backwards ? n->note->prev : n->note->next; }

/* the selected note steps along the list to the next node of the shown controller; returns the node (0: none) */
static PakNoteHandle *walk(int backwards)
{
    PakNoteHandle *selected = note_selected();
    PakNoteHandle *t;

    if (selected == NULL)
        return NULL;
    t = note_link(selected, backwards);
    for (;;) {
        note_select(t);
        if (t == NULL)
            return NULL;
        if ((s32)ctl == note_port(t))
            return t;
        t = note_link(t, backwards);
    }
}
/* none found: from the list end (last for backwards, first otherwise) */
static PakNoteHandle *walk_wrap(int from_last, int backwards)
{
    PakNoteHandle *t = from_last ? note_last() : note_first();

    note_select(t);
    if (t == NULL)
        return NULL;
    if ((s32)ctl == note_port(t))
        return t;
    for (;;) {
        t = note_link(t, backwards);
        note_select(t);
        if (t == NULL)
            return NULL;
        if ((s32)ctl != note_port(t))
            continue;
        return t;
    }
}

/* the repeat word's step: 0x1000 -1, 0x2000 +1, else 0 */
static s32 step_dir(u32 w) { return (w & 0x1000) ? -1 : (s32)(s8)((w & 0x2000) ? 1 : 0); }

/* the per-kind stat index (the words of the overlay that the pak screen calls port_status) and the table of the stats a kind offers */
static u32 *stat_index(u32 kind_value) { return &NAT_AT(fe_ovl_pak_screen, kind_value).port_status; }
static s8 stat_enabled(u32 kind_value, s32 i) { return NAT_AT(records_stat_enabled, (s32)(kind_value * 13u) + i); }

/* a stat index stepped by d until the stat is offered, wrapping 0..12 (negative -> 12) */
static void stat_cycle(u32 kind_value, s32 d)
{
    u32 *index = stat_index(kind_value);
    s32 v0 = (s32)*index;

    do {
        s32 t6 = (s32)((u32)v0 + (u32)d);

        *index = (u32)t6;
        v0 = t6;
        if (t6 < 0) {
            *index = 12;
            v0 = 12;
        }
        if (!(v0 < 13)) {
            *index = 0;
            v0 = 0;
        }
    } while (stat_enabled(kind_value, v0) == 0);
}

/* ---- 0x80392F28 ---------------------------------------------------------------------------------- */
void fe_rec_page_kind(void)
{
    s32 v0 = track;
    s32 i;

    if (v0 < 12)
        kind = 0;
    else if (v0 < 20)
        kind = 1;
    else if (v0 < 24)
        kind = 2;
    else if (v0 < 25)
        kind = 3;
    else if (v0 < 29) {
        kind = 4;
        records_arena = (s8)(v0 - 0x19);
    } else
        kind = 5;
    for (i = 0; i < 2; i++) {
        records_totals_enabled[i] = 1;
        records_totals_visible[i] = 1;
    }
}

/* ---- 0x80393004 ---------------------------------------------------------------------------------- */
void fe_rec_rows(void)
{
    s32 v0;
    s32 a3;
    s32 t1;
    s32 t3;
    s32 v1;

    records_row_enabled[0] = 1;
    records_row_visible[0] = 1;
    records_row_enabled[1] = 1;
    records_row_visible[1] = 1;
    records_row_enabled[2] = 0;
    v0 = (s32)NAT_AT(fe_ovl_pak_screen_803BA830, ctl).port_note_count;
    records_row_visible[2] = v0 < 1;
    a3 = (s32)((u32)v0 - 1);
    t1 = (s32)((u32)v0 - 2);
    t3 = (s32)((u32)v0 - 3);
    for (v1 = 0; v1 != 8; v1 += 4) {
        records_row_enabled[v1 + 6] = v1 < t3;
        records_row_visible[v1 + 6] = v1 < t3;
        records_row_enabled[v1 + 5] = v1 < t1;
        records_row_visible[v1 + 5] = v1 < t1;
        records_row_enabled[v1 + 4] = v1 < a3;
        records_row_visible[v1 + 4] = v1 < a3;
        records_row_enabled[v1 + 3] = v1 < v0;
        records_row_visible[v1 + 3] = v1 < v0;
    }
}

/* ---- 0x803930B8 ---------------------------------------------------------------------------------- */
void fe_rec_pak_counts(void)
{
    s32 port;

    for (port = 0; port != 4; port++) {
        u32 *count = &NAT_AT(fe_ovl_pak_screen_803BA830, port).port_note_count;
        const PakNoteHandle *n;

        if (NAT_AT(pads, port).connected == 0) {
            *count = (u32)-4;
            continue;
        }
        if (pp_pak_enabled_get(port) == 0) {
            *count = (u32)-1;
            continue;
        }
        if (pp_pak_state_byte5_get(port) != 0) {
            *count = (u32)-2;
            continue;
        }
        if (pp_pak_state_byte6_get(port) != 0) {
            *count = (u32)-3;
            continue;
        }
        *count = 0;
        for (n = note_first(); n != NULL; n = n->note->next) {
            if (port == note_port(n))
                *count = *count + 1;
        }
    }
}

/* ---- 0x803931C0 ---------------------------------------------------------------------------------- */
void fe_rec_page(s32 a0)
{
    page_3BA804 = (u32)a0;
    if (a0 == 0) {
        fe_rec_pak_counts();
        fe_rec_rows();
        dlg_a = 0;
        dlg_c = 0;
        dlg_b = 0;
        conf_3BA80C = 0;
    } else if (a0 == 1) {
        if (note == NULL && !(track < 0x1D)) {
            u32 a1 = kind;
            u32 *index = stat_index(a1);
            s32 v0;

            track = 0;
            v0 = (s32)*index;
            if (stat_enabled(a1, v0) == 0) {
                do {
                    s32 t6 = v0 + 1;

                    *index = (u32)t6;
                    v0 = t6;
                    if (!(t6 < 13)) {
                        *index = 0;
                        v0 = 0;
                    }
                } while (stat_enabled(a1, v0) == 0);
            }
        }
        fe_rec_page_kind();
    }
    snap_3BA7D4 = 1;
}

/* ---- 0x803932E4 ---------------------------------------------------------------------------------- */
void fe_rec_leave(void)
{
    s32 i;

    for (i = 0; i != ROW_COUNT; i++) {
        ScreenRow *r = row_at(i);

        if (r->node == NO_NODE)
            continue;
        scene_node_release_one((s16)r->node);
        r->node = NO_NODE;
    }
    setup_3BA7D0 = 0;
    if (records_box != 0) {
        pp_ui_box_release((arr_80116DE4_t *)nat_map_host(records_box));
        records_box = 0;
    }
    if (records_blit != 0) {
        RemoveBlit((Blit *)nat_map_host(records_blit));
        records_blit = 0;
    }
    pp_view_frame_quads_free();
    done_3B6528 = 0;
}

/* ---- 0x80393B3C ---------------------------------------------------------------------------------- */
/* x / y / z of a position stored, each reloaded and multiplied by 1.0f, as the ROM */
static void position_set(f32 *pos, f32 x, f32 y, f32 z)
{
    pos[1] = y;
    pos[0] = x;
    pos[2] = z;
    pos[0] = pos[0] * 1.0f;
    pos[1] = pos[1] * 1.0f;
    pos[2] = pos[2] * 1.0f;
}

void fe_rec_setup(void)
{
    u32 colour;
    f32 tilt;
    f32 y;
    f32 depth;
    s32 i;

    curr = 0;
    note_select(NULL);
    fe_rec_page(0);
    pp_view_frame_quads_create();
    colour = records_node_colour;
    for (i = 0; i != ROW_COUNT; i++) {
        ScreenRow *r = row_at(i);
        s32 record;
        u32 flags;
        s32 h;

        if (r->node != NO_NODE)
            continue;
        identity_set(r->mat);
        record = pp_res_record_find_by_name((const u8 *)nat_ptr(NAT_AT(records_row_names, r->kind)), 0, (s8)lang_index(), 1);
        flags = r->kind == 0 || r->kind == 1 || r->kind == 2 || r->kind == 7 || r->kind == 8 || r->kind == 9 || r->kind == 10 || r->kind == 11
                    ? SOUND_ROW_KINDS : 0;
        h = pp_sign_extend_call((u32)record, nat_map_n64(r->mat), -1, flags);
        r->node = h;
        scene_node_color_set((s16)h, &colour);
        scene_node_hide(r->node, 1, 15);
        scene_node_show(r->node, 0, 15);
    }
    node_texture_set(row_at(ROW_TITLE), texture_find(records_tex_title));
    identity_set(row_at(ROW_TITLE)->mat);
    tilt = records_setup_tilt;
    mat3_tilt_x(tilt, mat_rows(row_at(ROW_TITLE)->mat));
    position_set(row_at(ROW_TITLE)->pos, 0.0f, 115.0f, 200.0f);
    node_texture_set(row_at(ROW_HEADING), texture_find(records_tex_heading));
    node_texture_set(row_at(ROW_LABEL_A), texture_find(records_tex_label));
    identity_set(row_at(ROW_LABEL_A)->mat);
    mat3_tilt_x(tilt, mat_rows(row_at(ROW_LABEL_A)->mat));
    y = records_setup_y;
    depth = 100.0f;
    row_at(ROW_LABEL_A)->pos[1] = y;
    row_at(ROW_LABEL_A)->pos[2] = depth;
    row_at(ROW_LABEL_A)->pos[0] = records_setup_x_a;
    mat3_scale(mat_rows(row_at(ROW_LABEL_A)->mat), mat_rows(row_at(ROW_LABEL_A)->mat), 0.5f);
    identity_set(row_at(ROW_LABEL_B)->mat);
    mat3_tilt_x(tilt, mat_rows(row_at(ROW_LABEL_B)->mat));
    mat3_turn_z(records_setup_turn, mat_rows(row_at(ROW_LABEL_B)->mat));
    row_at(ROW_LABEL_B)->pos[1] = y;
    row_at(ROW_LABEL_B)->pos[2] = depth;
    row_at(ROW_LABEL_B)->pos[0] = records_setup_x_b;
    node_texture_set(row_at(ROW_LABEL_C), texture_find(records_tex_label_c));
    identity_set(row_at(ROW_LABEL_C)->mat);
    mat3_tilt_x(tilt, mat_rows(row_at(ROW_LABEL_C)->mat));
    position_set(row_at(ROW_LABEL_C)->pos, records_setup_x_c, y, depth);
    mat3_scale(mat_rows(row_at(ROW_LABEL_C)->mat), mat_rows(row_at(ROW_LABEL_C)->mat), 0.5f);
    identity_set(row_at(ROW_LABEL_D)->mat);
    mat3_tilt_x(tilt, mat_rows(row_at(ROW_LABEL_D)->mat));
    position_set(row_at(ROW_LABEL_D)->pos, records_setup_x_d, y, depth);
    setup_3BA7D0 = 1;
    snap_3BA7D4 = 1;
    pp_view_records_reset_all();
    records_box = ui_box_create(-0x14, 0, -0xA, 0xA, 0xC0, 0, 0, 0);
    records_blit = NewMultiBlit(0, 0, MULTIBLIT_RECORDS, 1);
    dlg_a = 0;
    dlg_c = 0;
    dlg_b = 0;
    conf_3BA80C = 0;
    done_3B6528 = 1;
}

/* ---- 0x8039338C ---------------------------------------------------------------------------------- */
/* the records page's row selection moves to the row above (or wraps) until an enabled one is found; the note follows the row */
static s32 row_step_back_no_move(s32 a0)
{
    do {
        s32 t8 = (s32)((u32)a0 - 1);

        curr = t8;
        a0 = t8;
        if (t8 < 0) {
            curr = 10;
            a0 = 10;
        }
        if (!(a0 < 3) && a0 < 11) {
            if (NAT_AT(records_row_enabled, a0) == 1) {
                if (walk(1) == NULL)
                    note_select(note_last());
                break;
            }
        }
        note_select(NULL);
    } while (NAT_AT(records_row_enabled, a0) == 0);
    return a0;
}

void fe_rec_records_input(void)
{
    s32 a0 = curr;
    u32 e;

    if (NAT_AT(records_row_enabled, a0) == 0) {
        conf_3BA80C = 0;
        a0 = row_step_back_no_move(a0);
    }
    do {
        if (dlg_c == 1)
            break;
        if (dlg_a == 1) {
            u32 w = any_repeat;

            if (w & 0x3000) {
                pp_menu_input_sound_leftright((s32)w);
                dlg_b = dlg_b == 0;
            }
            break;
        }
        if (a0 == 1 && (any_cur & 0x3000)) {
            u32 w = any_repeat;

            if (w & 0x1000) {
                pp_menu_input_sound_leftright((s32)w);
                ctl = (s8)(ctl - 1);
                if (ctl < 0)
                    ctl = 3;
            } else if (w & 0x2000) {
                pp_menu_input_sound_leftright((s32)w);
                ctl = (s8)(ctl + 1);
                if (!(ctl < 4))
                    ctl = 0;
            }
            fe_rec_rows();
            snap_3BA7D4 = 1;
            break;
        }
        if (!(a0 < 3) && a0 < 12 && (any_cur & 0x3000)) {
            if (any_edge & 0x3000) {
                pp_menu_input_sound_leftright((s32)any_repeat);
                conf_3BA80C = conf_3BA80C == 0;
            }
            break;
        }
        {
            u32 w = any_repeat;

            if (w & 0x400) {
                pp_menu_input_sound_updown((s32)w);
                conf_3BA80C = 0;
                a0 = curr;
                do {
                    s32 t7;

                    if (a0 == 3 && NAT_AT(records_row_enabled, a0) == 1) {
                        if (walk(1) != NULL)
                            break;
                    }
                    t7 = (s32)((u32)a0 - 1);
                    curr = t7;
                    a0 = t7;
                    if (t7 < 0) {
                        curr = 10;
                        a0 = 10;
                    }
                    if (!(a0 < 3) && a0 < 11) {
                        if (NAT_AT(records_row_enabled, a0) == 1) {
                            if (walk(1) == NULL)
                                walk_wrap(1, 1);
                            break;
                        }
                    }
                    note_select(NULL);
                } while (NAT_AT(records_row_enabled, a0) == 0);
            } else if (w & 0x800) {
                pp_menu_input_sound_updown((s32)w);
                conf_3BA80C = 0;
                a0 = curr;
                do {
                    s32 t8;

                    if (a0 == 10 && NAT_AT(records_row_enabled, a0) == 1) {
                        if (walk(0) != NULL)
                            break;
                    }
                    t8 = (s32)((u32)a0 + 1);
                    curr = t8;
                    a0 = t8;
                    if (!(t8 < 11)) {
                        curr = 0;
                        a0 = 0;
                    }
                    if (!(a0 < 3) && a0 < 11) {
                        if (NAT_AT(records_row_enabled, a0) == 1) {
                            if (walk(0) == NULL)
                                walk_wrap(0, 0);
                            break;
                        }
                    }
                    note_select(NULL);
                } while (NAT_AT(records_row_enabled, a0) == 0);
            }
        }
    } while (0);

    e = any_edge;
    if (e & 2) {
        if (conf_3BA80C == 1) {
            pp_menu_input_sound_play((s32)e);
            if (dlg_c == 1) {
                dlg_c = 0;
                return;
            }
            if (dlg_a == 1) {
                if (dlg_b == 1) {
                    PakNoteHandle *selected = note_selected();

                    if (selected != NULL) {
                        if (pp_profile_progress_erase((ProfileRef *)(selected)) != 0)
                            dlg_c = 1;
                    } else {
                        s32 i;

                        for (i = 0; i != 4; i++)
                            pp_profile_progress_erase((ProfileRef *)(&default_car[i]));
                        dlg_c = 1;
                    }
                }
                dlg_a = 0;
                return;
            }
            {
                PakNoteHandle *selected = note_selected();

                if (selected != NULL)
                    pp_text_strcpy(records_dialog_text, &selected->note->name[2]);
                else
                    pp_text_strcpy(records_dialog_text, nat_str_entry(lang_text.strs, 0x2C4));
            }
            dlg_a = 1;
            dlg_b = 0;
            return;
        }
        a0 = curr;
        if (a0 != 0 && (a0 < 3 || !(a0 < 11)))
            return;
        pp_menu_input_sound_play((s32)e);
        {
            PakNoteHandle *selected = note_selected();

            if (selected != NULL) {
                if (pp_profile_load((ProfileRef *)(selected)) == 0)
                    return;
                pp_pak_file_active_set((PakNoteHandle *)nat_map_host(note_selected()->note->func), 1);
                fe_rec_page(1);
                return;
            }
        }
        records_tables_clear();
        {
            s32 i;
            PakNoteHandle *n;

            for (i = 0; i != 4; i++) {
                stats_totals_accumulate((const ProfileRef *)(&default_car[i]));
                records_merge_player((const ProfileRef *)(&default_car[i]));
            }
            for (n = note_first(); n != NULL; n = n->note->next) {
                if (n->note->image != 0) {
                    stats_totals_accumulate((const ProfileRef *)(n));
                    records_merge_player((const ProfileRef *)(n));
                } else {
                    if (pp_profile_load((ProfileRef *)(n)) == 0)
                        return;
                    stats_totals_accumulate((const ProfileRef *)(n));
                    records_merge_player((const ProfileRef *)(n));
                    pp_pak_note_image_release((PakImageObj *)(n));
                }
            }
        }
        fe_rec_page(1);
        return;
    }
    if (e & 5) {
        pp_menu_input_sound_play((s32)e);
        if (dlg_c == 1) {
            dlg_c = 0;
            return;
        }
        if (dlg_a == 1) {
            dlg_a = 0;
            return;
        }
        fe_rec_leave();
        pp_set_next_game_state(0x10);
    }
}

/* ---- 0x80394058 ---------------------------------------------------------------------------------- */
void fe_rec_screen(void)
{
    if (done_3B6528 == 0)
        fe_rec_setup();
    fe_rec_pak_counts();
    fe_rec_rows();
    if (!((s32)NAT_AT(fe_ovl_pak_screen_803BA830, ctl).port_note_count > 0)) {
        if (note != NULL)
            fe_rec_page(0);
        note_select(NULL);
    }
    if (abort_flag != 0) {
        fe_rec_leave();
        pp_set_next_game_state(0x10);
        fe_rec_draw();
        return;
    }
    if (page_3BA804 == 0) {
        fe_rec_records_input();
        fe_rec_draw();
        return;
    }
    if (page_3BA804 != 1) {
        fe_rec_draw();
        return;
    }
    if (any_cur & 0x3000) {
        u32 t0 = any_repeat;

        if (curt == 0) {
            s32 a1 = step_dir(t0);

            if (a1 != 0) {
                PakNoteHandle *selected;
                s32 v0;
                s32 lim;

                pp_menu_input_sound_leftright((s32)t0);
                selected = note_selected();
                v0 = track;
                lim = selected == NULL ? 0x1C : 0x1D;
                do {
                    track = (s8)(v0 + a1);
                    v0 = track;
                    if (v0 < 0) {
                        track = (s8)lim;
                        v0 = track;
                    }
                    if (lim < v0) {
                        track = 0;
                        v0 = track;
                    }
                } while (NAT_AT(records_track_enabled, v0) == 0);
                fe_rec_page_kind();
            }
        } else {
            s32 a2 = step_dir(t0);

            if (a2 != 0) {
                pp_menu_input_sound_leftright((s32)t0);
                stat_cycle(kind, a2);
                fe_rec_page_kind();
            }
        }
    } else {
        u32 t0 = any_repeat;

        if (t0 & 0x400) {
            s32 a0;

            pp_menu_input_sound_updown((s32)t0);
            a0 = (s32)curt;
            do {
                s32 t6 = (s32)((u32)a0 - 1);

                curt = (u32)t6;
                a0 = t6;
                if (t6 < 0) {
                    curt = 1;
                    a0 = 1;
                }
            } while (NAT_AT(records_totals_enabled, a0) == 0);
        } else if (t0 & 0x800) {
            s32 a0;

            pp_menu_input_sound_updown((s32)t0);
            a0 = (s32)curt;
            do {
                s32 t6 = (s32)((u32)a0 + 1);

                curt = (u32)t6;
                a0 = t6;
                if (!(t6 < 2)) {
                    curt = 0;
                    a0 = 0;
                }
            } while (NAT_AT(records_totals_enabled, a0) == 0);
        }
    }
    {
        u32 t0 = kind;
        u32 *index = stat_index(t0);
        s32 v0 = (s32)*index;
        s32 a0 = (s32)curt;
        s32 t8 = stat_enabled(t0, v0);
        s32 t1 = NAT_AT(records_totals_enabled, a0);

        if (t8 == 0) {
            do {
                s32 t7 = v0 + 1;

                *index = (u32)t7;
                v0 = t7;
                if (!(t7 < 13)) {
                    *index = 0;
                    v0 = 0;
                }
            } while (stat_enabled(t0, v0) == 0);
        }
        if (t1 == 0) {
            do {
                s32 t = (s32)((u32)a0 - 1);

                curt = (u32)t;
                a0 = t;
                if (t < 0) {
                    curt = 1;
                    a0 = 1;
                }
            } while (NAT_AT(records_totals_enabled, a0) == 0);
        }
    }
    {
        u32 e = any_edge;

        if (e & 7) {
            pp_menu_input_sound_play((s32)e);
            fe_rec_page(0);
            if (note_selected() != NULL) {
                pp_pak_file_active_set((PakNoteHandle *)nat_map_host(note_selected()->note->func), 0);
                pp_pak_note_image_release((PakImageObj *)(note_selected()));
            }
        }
    }
    fe_rec_draw();
}

/* ---- 0x803923B0 / 0x803915E8 common: the title matrix ------------------------------------------- */
/* Walks the rows' visible flags for the title: the count of visible rows (a1) and of those before the cursor (a0) place the title's y; the heading row follows its
 * turn (turn: the angle advances by turn x dt and wraps at turn) and its matrix is reset, its position is set from the screen's depth and base. Returns the y of
 * the first row (through *ytop) and the number of visible rows before the cursor, as a float (through *before); `pos` receives the heading's position as it was. */
static void title_block(const s8 *flags, s32 nrows, s32 cursor, f32 *pos, f32 turn, f32 *first_y, f32 *before)
{
    s32 shown = 0;
    s32 passed = 0;
    s32 v0;
    f32 f2;
    f32 f8;
    f32 f10;
    f32 f0;
    f32 y;
    f32 f22;
    ScreenRow *title = row_at(ROW_HEADING);
    f32 angle;
    f32 depth;
    f32 view_depth;
    f32 x0;
    f32 m;
    f32 yy;

    for (v0 = 0; v0 != nrows; v0++) {
        if (flags[v0] == 0)
            continue;
        shown++;
        if (v0 < cursor)
            passed++;
    }
    f2 = (f32)(shown - 1);
    f8 = f2 * rowh;
    f0 = ytop - ybot;
    f10 = f8 * scale_3B64E8;
    if (f0 < f10) {
        f22 = (f32)passed;
        y = ytop - (f22 * f0) / f2;
    } else {
        f22 = (f32)passed;
        y = ytop - (f22 * rowh) * scale_3B64E8;
    }
    pos[0] = title->pos[0];
    pos[1] = title->pos[1];
    pos[2] = title->pos[2];
    f2 = turn;
    title->angle = title->angle + f2 * tick_dt;
    angle = title->angle;
    if (f2 < angle)
        title->angle = angle - f2;
    identity_set(title->mat);
    depth = records_title_depth;
    view_depth = records_view_depth;
    x0 = xbase * depth;
    title->pos[2] = depth;
    m = -165.0f * scale_3B64E8;
    yy = y * depth;
    title->pos[0] = x0 / view_depth + m;
    title->pos[1] = yy / view_depth;
    *first_y = y;
    *before = f22;
}

/* the heading's matrix after the follow: the turn about z, the tilt about x, the scale; returns the tilt */
static f32 title_matrix(f32 tilt, f32 scale_factor)
{
    ScreenRow *title = row_at(ROW_HEADING);
    f32 a2;

    mat3_turn_z(title->angle, mat_rows(title->mat));
    mat3_tilt_x(tilt, mat_rows(title->mat));
    a2 = scale_3B64E8 * scale_factor;
    mat3_scale(mat_rows(title->mat), mat_rows(title->mat), a2);
    return tilt;
}

/* a value row r placed next to row `row` at x offset xoff x scale: matrix, texture, colour, shown */
static void value_row(u32 *colour, const ScreenRow *row, ScreenRow *r, f32 xoff, f32 lim, const void *texture, s8 shown)
{
    f32 f16 = scale_3B64E8;
    u8 alpha;

    r->pos[0] = xoff * f16 + xbase;
    r->pos[1] = row->pos[1];
    r->pos[2] = row->pos[2];
    r->angle = row->angle;
    mat3_scale(identity_rows(), mat_rows(r->mat), f16);
    mat3_tilt_x(r->angle - lim, mat_rows(r->mat));
    node_texture_set(r, texture);
    alpha = row->alpha;
    r->alpha = alpha;
    scene_node_color_set(node_of(r), colour);
    node_show(r->node, shown != 0 && row->alpha != 0);
}

/* one row's texture, colour and visibility (the alpha goes into the colour word's low byte); returns the texture */
static void *row_text(u32 *colour, ScreenRow *row, f32 lim, const u8 *name_hi, const u8 *name_lo, s8 shown)
{
    void *texture = lim < row->angle ? texture_find(name_hi) : texture_find(name_lo);
    u8 alpha;

    node_texture_set(row, texture);
    alpha_of(row, row->pos[1]);
    if (shown == 0)
        row->alpha = 0;
    alpha = row->alpha;
    *colour = (*colour & ~0xFFu) | alpha;
    scene_node_color_set(node_of(row), colour);
    node_show(row->node, shown != 0 && row->alpha != 0);
    return texture;
}

/* ---- 0x803923B0 ---------------------------------------------------------------------------------- */
void fe_rec_draw(void)
{
    u32 colour;
    f32 pos[3];
    f32 f26;
    f32 f22;
    f32 f24;
    f32 f28;
    f32 f30;
    f32 lim;
    u8 settled = 1;
    s32 i;
    s32 row_no;

    if (setup_3BA7D0 == 0)
        return;
    if (page_3BA804 == 0) {
        fe_rec_records_draw();
        return;
    }
    if (page_3BA804 != 1)
        return;
    colour = totals_rows_colour;
    title_block(records_totals_visible, 2, (s32)curt, pos, records_totals_title_turn, &f26, &f22);
    if (snap_3BA7D4 == 0)
        title_follow(pos[1], scale_3B64E8);
    f24 = title_matrix(records_totals_title_tilt, records_totals_title_scale);
    f28 = (f22 * rowh) * scale_3B64E8 + f26;
    for (i = 0; i < ROW_TOTALS_FIRST; i++)
        scene_node_hide(row_at(i)->node, 1, 15);
    f30 = records_totals_tilt_step;
    lim = records_totals_tilt_limit;
    for (row_no = ROW_TOTALS_FIRST; row_no != ROW_TOTALS_FIRST + 2; row_no++) {
        ScreenRow *row = row_at(row_no);
        s32 cur = (s32)curt;
        int selected = row_no == cur + 11;
        s8 shown = NAT_AT(records_totals_visible, row_no - ROW_TOTALS_FIRST);
        f32 f16;
        void *texture;

        tilt_to(&row->angle, selected, selected ? lim : 0.0f, f30);
        pos[0] = row->pos[0];
        pos[1] = row->pos[1];
        pos[2] = row->pos[2];
        f16 = scale_3B64E8;
        row->pos[1] = f28;
        row->pos[0] = -140.0f * f16 + xbase;
        row->pos[2] = records_view_depth;
        if (snap_3BA7D4 == 0 && row_follow(row, pos[1], f16))
            settled = 0;
        mat3_scale(identity_rows(), mat_rows(row->mat), f16);
        mat3_tilt_x(row->angle - f24, mat_rows(row->mat));
        texture = row_text(&colour, row, f24, records_totals_row_tex_hi, records_totals_row_tex_lo, shown);
        if (row_no == ROW_TOTALS_FIRST) {
            /* the ROM reads this row's flag from the byte after the cursor's high bytes (the second byte of the cursor word), not from the flag table */
            value_row(&colour, row, row_at(ROW_TOTALS_VALUE_A), 100.0f, f24, texture, (s8)((u32)curr >> 16));
        } else {
            value_row(&colour, row, row_at(ROW_TOTALS_VALUE_B), 100.0f, f24, texture, NAT_AT(records_totals_visible, row_no - ROW_TOTALS_FIRST));
        }
        if (shown == 1)
            f28 = f28 - rowh * scale_3B64E8;
    }
    for (i = ROW_TOTALS_FIRST + 2; i != ROW_COUNT; i++)
        node_show(row_at(i)->node, !(i < ROW_TOTALS_FIRST + 4));
    if (settled == 1)
        vrow = 0.0f;
    snap_3BA7D4 = 0;
}

/* ---- 0x803915E8 ---------------------------------------------------------------------------------- */
void fe_rec_records_draw(void)
{
    u32 colour;
    f32 pos[3];
    f32 f24;
    f32 f22;
    f32 f26;
    f32 f28;
    f32 f30;
    f32 lim;
    u8 settled = 1;
    s32 i;
    s32 s6;
    s32 t7 = dlg_a;

    colour = records_rows_colour;
    if (t7 == 1 || dlg_c == 1) {
        for (i = 0; i != ROW_COUNT; i++)
            node_show(row_at(i)->node, i == ROW_TITLE || i == ROW_LABEL_A || i == ROW_LABEL_C || i == ROW_LABEL_D);
        return;
    }
    for (i = 0; i != ROW_COUNT; i++) {
        int hidden = i == ROW_DIALOG || i == ROW_TOTALS_VALUE_A || i == ROW_TOTALS_VALUE_B;

        node_show(row_at(i)->node, !hidden);
    }
    title_block(records_row_visible, ROW_PAGE_COUNT, curr, pos, records_title_turn, &f24, &f22);
    if (snap_3BA7D4 == 0)
        title_follow(pos[1], scale_3B64E8);
    f26 = title_matrix(records_title_tilt, records_title_scale);
    f28 = records_row_tilt_step;
    f30 = (f22 * rowh) * scale_3B64E8 + f24;
    lim = records_row_tilt_limit;
    for (s6 = 0; s6 != ROW_PAGE_COUNT; s6++) {
        ScreenRow *row = row_at(s6);
        s8 shown = NAT_AT(records_row_visible, s6);
        int up = s6 == curr && conf_3BA80C == 0;
        u32 row_kind = (u32)row->kind;
        f32 f18;
        f32 xo;
        void *texture;

        tilt_to(&row->angle, up, up ? lim : 0.0f, f28);
        pos[0] = row->pos[0];
        pos[1] = row->pos[1];
        pos[2] = row->pos[2];
        f18 = scale_3B64E8;
        xo = row_kind == 11 ? 0.0f : row_kind == 9 ? -80.0f : -120.0f;
        row->pos[0] = xo * f18 + xbase;
        row->pos[1] = f30;
        row->pos[2] = records_view_depth;
        if (snap_3BA7D4 == 0 && row_follow(row, pos[1], f18))
            settled = 0;
        mat3_scale(identity_rows(), mat_rows(row->mat), f18);
        mat3_tilt_x(row->angle - f26, mat_rows(row->mat));
        texture = row_text(&colour, row, f26, records_row_tex_hi, records_row_tex_lo, shown);
        if (s6 == 1) {
            value_row(&colour, row, row_at(ROW_VALUE_RECORDS), 160.0f, f26, texture, shown);
        } else {
            s32 v0 = curr;

            if (v0 < 3 || !(v0 < 11)) {
                ScreenRow *confirm = row_at(ROW_CONFIRM);

                confirm->angle = 0.0f;
                scene_node_hide(confirm->node, 1, 15);
            } else if (s6 == v0) {
                ScreenRow *confirm = row_at(ROW_CONFIRM);
                int c = conf_3BA80C != 0;
                void *marker;
                u8 alpha;

                f18 = scale_3B64E8;
                confirm->pos[0] = 120.0f * f18 + xbase;
                confirm->pos[1] = row->pos[1];
                confirm->pos[2] = row->pos[2];
                tilt_to(&confirm->angle, c, c ? lim : 0.0f, f28);
                mat3_scale(identity_rows(), mat_rows(confirm->mat), f18);
                mat3_tilt_x(confirm->angle - f26, mat_rows(confirm->mat));
                marker = f26 < confirm->angle ? texture_find(records_confirm_tex_hi) : texture_find(records_confirm_tex_lo);
                node_texture_set(confirm, marker);
                alpha = row->alpha;
                confirm->alpha = alpha;
                scene_node_color_set(node_of(confirm), &colour);
                node_show(confirm->node, shown != 0 && confirm->alpha != 0);
            }
        }
        if (shown == 1)
            f30 = f30 - rowh * scale_3B64E8;
    }
    for (i = ROW_PAGE_COUNT; i != ROW_PAGE_COUNT + 2; i++)
        scene_node_hide(row_at(i)->node, 1, 15);
    if (settled == 1)
        vrow = 0.0f;
    snap_3BA7D4 = 0;
}

/* ---- registration ------------------------------------------------------------------------------- */
#define RET0 PPRet r; memset(&r, 0, sizeof r)
static PPRet t_screen(const PPArg *a) { RET0; (void)a; fe_rec_screen(); return r; }
static PPRet t_setup(const PPArg *a) { RET0; (void)a; fe_rec_setup(); return r; }
static PPRet t_input(const PPArg *a) { RET0; (void)a; fe_rec_records_input(); return r; }
static PPRet t_leave(const PPArg *a) { RET0; (void)a; fe_rec_leave(); return r; }
static PPRet t_page(const PPArg *a) { RET0; fe_rec_page((s32)a[0].v.i); return r; }
static PPRet t_counts(const PPArg *a) { RET0; (void)a; fe_rec_pak_counts(); return r; }
static PPRet t_rows(const PPArg *a) { RET0; (void)a; fe_rec_rows(); return r; }
static PPRet t_kind(const PPArg *a) { RET0; (void)a; fe_rec_page_kind(); return r; }
static PPRet t_draw(const PPArg *a) { RET0; (void)a; fe_rec_draw(); return r; }
static PPRet t_rdraw(const PPArg *a) { RET0; (void)a; fe_rec_records_draw(); return r; }
static const PPPortInfo e_screen = { "fe_rec_screen", 0x80394058u, "", 'v', 32, t_screen, 'A' };
static const PPPortInfo e_setup = { "fe_rec_setup", 0x80393B3Cu, "", 'v', 32, t_setup, 'A' };
static const PPPortInfo e_input = { "fe_rec_records_input", 0x8039338Cu, "", 'v', 32, t_input, 'A' };
static const PPPortInfo e_leave = { "fe_rec_leave", 0x803932E4u, "", 'v', 32, t_leave, 'A' };
static const PPPortInfo e_page = { "fe_rec_page", 0x803931C0u, "i", 'v', 32, t_page, 'A' };
static const PPPortInfo e_counts = { "fe_rec_pak_counts", 0x803930B8u, "", 'v', 32, t_counts, 'A' };
static const PPPortInfo e_rows = { "fe_rec_rows", 0x80393004u, "", 'v', 32, t_rows, 'A' };
static const PPPortInfo e_kind = { "fe_rec_page_kind", 0x80392F28u, "", 'v', 32, t_kind, 'A' };
static const PPPortInfo e_draw = { "fe_rec_draw", 0x803923B0u, "", 'v', 32, t_draw, 'A' };
static const PPPortInfo e_rdraw = { "fe_rec_records_draw", 0x803915E8u, "", 'v', 32, t_rdraw, 'A' };
const PPPortInfo *const fe10_ptrec_entries[] = { &e_screen, &e_setup, &e_input, &e_leave, &e_page, &e_counts, &e_rows,
                                                 &e_kind, &e_draw, &e_rdraw, NULL };
/* the ports registered in production: all ten RECORDS-screen functions */
const PPPortInfo *const fe10_ptrec_validated[] = { &e_setup, &e_rows, &e_screen, &e_input, &e_leave, &e_page, &e_counts,
                                                   &e_kind, &e_draw, &e_rdraw, NULL };

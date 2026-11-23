/*
 * options_menu_setup — builds the options screen.
 *
 * Creates the screen's models and blits and the row records (14 rows) from the option table, positioning them with title_pos_calc and the camera records, and sets the cursor and scroll state.
 *
 * ROM: 0x800DABDC (1540 bytes)
 *
 * Native: the rows are arr_8011650C (32 records of 64 bytes: kind, scene node, angle, matrix, position, alpha; the model's extension of the generated block), the
 * row enables options_menu_rows, the row names options_row_names, the texture names of the badges options_tex_*, the blit descriptors of the two screens
 * options_list_blit / options_page_blit. The callees are called with typed arguments: the row's transform (its matrix and position are one Xform) for the scene node,
 * the NlTexture of a name for the texture words, the descriptor for the blit chain; the error word of MBOX_FindTexture_Err is a local. The word at 0x8015690C
 * (the pad of player 0) has no member of its own in the model: its bytes are effect_objs[98].pos[1] (the effect pool's last elements run over it), read as the s32 they are.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_host.h"
#include "native/nat_bounds.h"
#include "audio/nat_frame.h"
void pp_view_records_reset_all(void);
void pp_options_title_box_place(void);
void *pp_MBOX_FindTexture_Err(const char *name, s16 *out, s8 lo, s8 hi, s32 err);
s32 scene_node_create(s32 id, Xform *object, s16 parent, s32 flags);   /* render/scene_node_create.c */
s32 pp_res_record_find_by_name(const u8 *name, s8 first, s8 last, s8 complain);
void mat3_tilt_x(f32 angle, f32 (*uv)[3]);
void pp_scene_node_tex_set(s16 node_index, NlTexture *tex, s32 word);
Blit *pp_NewMultiBlit(s16 ulx, s16 uly, const BlitDescriptor *mblit, s16 nblits);   /* hud/NewMultiBlit.c */
arr_80116DE4_t * pp_ui_box_create(s32 x1, s32 y1, s32 x2, s32 y2, s32 style, s32 word40, s32 word44, s32 own);

static const f32 identity[9] = { 1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f };   /* the 3x3 identity the ROM keeps at 0x8011418C */
s32 pp_text_font_set(s32 selection);

void pp_options_menu_setup(void);
s16 pp_text_line_height(void);
void pp_view_frame_quads_create(void);
void mat3_scale(const f32 (*src)[3], f32 (*dst)[3], f32 scale);
void controller_and_player_input_clear(void);

/* the row's transform: its matrix and the position that follows it (+12 .. +60 of the record) are one Xform, the owner the row's scene node follows */
static Xform *row_xform(arr_8011650C_t *row) { return (Xform *)(void *)row->mat; }

/* the texture record named `name` of the loaded banks, for the scene node of row `row` */
static NlTexture *named_texture(const u8 *name)
{
    s16 id;

    return (NlTexture *)pp_MBOX_FindTexture_Err((const char *)name, &id, 0, (s8)(lang.unk_0_0 - 1), 1);
}

/* 0x8015690C: the pad index of player 0 (see the header) */
static s32 player0_pad(void)
{
    s32 v;

    memcpy(&v, &effect_objs[98].pos[1], sizeof v);
    return v;
}

void pp_options_menu_setup(void)
{
    s32 sp9C;
    s32 i;
    Blit *var_v0;
    s32 temp_s4;
    s32 temp_s4_2;
    s16 temp_s4_3;
    f32 temp_f20;
    f32 temp_f22;

    options_80117428.synced = 1;
    nat_text_lock_take();
    pp_text_font_set(13);
    nat_text_lock_give();
    temp_s4 = 210 - pp_text_line_height() * 2;
    nat_text_lock_take();
    pp_text_font_set(11);
    nat_text_lock_give();
    temp_s4_2 = temp_s4 - pp_text_line_height();
    options_menu_80149B84.row_count = 0;
    for (i = 0; i < 14; i++) {
        if (options_menu_rows[i].enabled != 0)
            options_menu_80149B84.row_count = (s16)(options_menu_80149B84.row_count + 1);
    }
    if (options_menu_80149B84.row_count < pp_div_s32(temp_s4_2, pp_text_line_height()))
        options_menu_80149B84.visible_rows = options_menu_80149B84.row_count;
    else
        options_menu_80149B84.visible_rows = (s16)pp_div_s32(temp_s4_2, pp_text_line_height());
    cursor_116D9C = 0;
    if (options_menu_rows[0].enabled == 0) {
        do {
            cursor_116D9C = (s16)(cursor_116D9C + 1);
            if (cursor_116D9C >= 14)
                cursor_116D9C = 0;
        } while (options_menu_rows[cursor_116D9C].enabled == 0);
    }
    options_menu_80149B84.scroll = cursor_116D9C;
    unk_80116DA0 = 0;
    if ((s32)gstate & 2080636926) {
        pp_view_frame_quads_create();
        sp9C = options_row_model_word;
        for (i = 0; i < 32; i++) {
            arr_8011650C_t *row = &arr_8011650C[i];
            if (row->handle == -1) {
                s32 kind;
                s32 name;
                s32 node;
                s32 flags;

                memcpy(row->mat, identity, sizeof identity);
                kind = row->kind;
                name = pp_res_record_find_by_name(NAT_AT(options_row_names, kind), 0, (s8)(lang.unk_0_0 - 1), 1);
                flags = (kind == 0 || kind == 1 || kind == 2) ? 270336 : 0;
                node = scene_node_create(name, row_xform(row), -1, flags);
                row->handle = node;
                NAT_AT(models, node).v3C = (u32)sp9C;
            }
        }
        pp_scene_node_tex_set((s16)arr_8011650C[28].handle, named_texture(options_tex_cursor), -1);
        pp_scene_node_tex_set((s16)arr_8011650C[29].handle, named_texture(options_tex_b1), -1);
        memcpy(arr_8011650C[29].mat, identity, sizeof identity);
        temp_f20 = options_arrow_tilt;
        mat3_tilt_x(temp_f20, (f32 (*)[3])(arr_8011650C[29].mat));
        temp_f22 = options_arrow_y;
        arr_8011650C[29].pos[1] = temp_f22;
        arr_8011650C[29].pos[2] = 1.0e2f;
        arr_8011650C[29].pos[0] = options_arrow_left_x;
        mat3_scale((const f32 (*)[3])arr_8011650C[29].mat, (f32 (*)[3])arr_8011650C[29].mat, 0.5f);
        memcpy(arr_8011650C[30].mat, identity, sizeof identity);
        mat3_tilt_x(temp_f20, (f32 (*)[3])(arr_8011650C[30].mat));
        arr_8011650C[30].pos[1] = temp_f22;
        arr_8011650C[30].pos[2] = 1.0e2f;
        arr_8011650C[30].pos[0] = options_arrow_right_x;
        pp_scene_node_tex_set((s16)arr_8011650C[31].handle, named_texture(options_tex_button_title), -1);
        memcpy(arr_8011650C[31].mat, identity, sizeof identity);
        mat3_tilt_x(temp_f20, (f32 (*)[3])(arr_8011650C[31].mat));
        arr_8011650C[31].pos[1] = 115.0f;
        arr_8011650C[31].pos[0] = 0.0f;
        arr_8011650C[31].pos[2] = 2.0e2f;
        options_menu.list_mode = 1;
        options_menu.snap = 1;
        pp_view_records_reset_all();
        var_v0 = pp_NewMultiBlit(0, 0, &options_list_blit, 1);
    } else {
        options_menu.controller_removed = (s8)(NAT_AT(pads, player0_pad()).connected == 0);
        nat_text_lock_take();
        pp_text_font_set(13);
        nat_text_lock_give();
        pp_options_title_box_place();
        temp_s4_3 = (s16)(pp_text_line_height() * 2 + 10);
        nat_text_lock_take();
        pp_text_font_set(11);
        nat_text_lock_give();
        pp_ui_box_create(40, temp_s4_3 - 4, 280, pp_text_line_height() * options_menu_80149B84.visible_rows + temp_s4_3 + 4, 176, 0, 0, 0);
        var_v0 = pp_NewMultiBlit(0, 0, &options_page_blit, 1);
    }
    options_menu.blit = var_v0;
    controller_and_player_input_clear();
    options_menu.built = 1;
}

PPRet pp_thunk_options_menu_setup(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_options_menu_setup();
    return r;
}
const PPPortInfo pp_info_options_menu_setup = { "options_menu_setup", 0x800DABDCu, "", 'v', 32, pp_thunk_options_menu_setup, 'g' };

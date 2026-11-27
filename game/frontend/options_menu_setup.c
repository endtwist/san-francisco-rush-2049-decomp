/*
 * options_menu_setup — builds the options screen.
 *
 * Counts the enabled rows, sizes the visible window from the text line height and sets the cursor and scroll state. In the attract states it creates
 * the scene nodes of the 32 slide rows (options_nodes: kind, scene node, angle, matrix, position, alpha), textures and positions the selector arrow
 * and the title button and starts the row blit (options_list_blit). Otherwise it creates the page box (options_page_blit) and the title box. Finally
 * it clears the controller and player input.
 *
 * The pad index of player 0 has no member of its own in the model: its bytes are effect_objs[98].pos[1] (the last elements of the effect pool run over
 * it), read as the s32 they are.
 *
 * ROM: 0x800DABDC (1540 bytes)
 */
#include "native/types.h"
#include "native/nat_host.h"
#include "native/nat_bounds.h"
#include "frontend/text_native.h"
void pp_view_records_reset_all(void);
void pp_options_title_box_place(void);
void *pp_MBOX_FindTexture_Err(const char *name, s16 *out, s8 lo, s8 hi, s32 err);
s32 scene_node_create(s32 id, Xform *object, s16 parent, s32 flags);   /* render/scene_node_create.c */
s32 pp_res_record_find_by_name(const u8 *name, s8 first, s8 last, s8 complain);
void mat3_tilt_x(f32 angle, f32 (*uv)[3]);
void pp_scene_node_tex_set(s16 node_index, NlTexture *tex, s32 word);
Blit *pp_NewMultiBlit(s16 ulx, s16 uly, const BlitDescriptor *mblit, s16 nblits);   /* hud/NewMultiBlit.c */

static const f32 identity[9] = { 1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f };

void pp_view_frame_quads_create(void);
void mat3_scale(const f32 (*src)[3], f32 (*dst)[3], f32 scale);
void controller_and_player_input_clear(void);

/* the row's transform: its matrix and the position that follows it are one Xform, the owner the row's scene node follows */
static Xform *row_xform(OptionsNode *row) { return (Xform *)(void *)row->mat; }

/* the texture record named `name` of the loaded banks, for the scene node of row `row` */
static NlTexture *named_texture(const u8 *name)
{
    s16 id;

    return (NlTexture *)pp_MBOX_FindTexture_Err((const char *)name, &id, 0, (s8)(lang.language - 1), 1);
}

/* the pad index of player 0 (see the header) */
static s32 player0_pad(void)
{
    s32 v;

    memcpy(&v, &effect_objs[98].pos[1], sizeof v);
    return v;
}

void pp_options_menu_setup(void)
{
    s32 row_model_word;
    s32 i;
    Blit *blit;
    s32 title_space;
    s32 rows_space;
    s16 list_y;
    f32 arrow_tilt;
    f32 arrow_y;

    options_sync.synced = 1;
    nat_text_lock_take();
    pp_text_font_set(13);
    nat_text_lock_give();
    title_space = 210 - pp_text_line_height() * 2;
    nat_text_lock_take();
    pp_text_font_set(11);
    nat_text_lock_give();
    rows_space = title_space - pp_text_line_height();
    options_list.row_count = 0;
    for (i = 0; i < 14; i++) {
        if (options_menu_rows[i].enabled != 0)
            options_list.row_count = (s16)(options_list.row_count + 1);
    }
    if (options_list.row_count < pp_div_s32(rows_space, pp_text_line_height()))
        options_list.visible_rows = options_list.row_count;
    else
        options_list.visible_rows = (s16)pp_div_s32(rows_space, pp_text_line_height());
    options_cursor = 0;
    if (options_menu_rows[0].enabled == 0) {
        do {
            options_cursor = (s16)(options_cursor + 1);
            if (options_cursor >= 14)
                options_cursor = 0;
        } while (options_menu_rows[options_cursor].enabled == 0);
    }
    options_list.scroll = options_cursor;
    options_exit_request = 0;
    if ((s32)gstate & 2080636926) {
        pp_view_frame_quads_create();
        row_model_word = options_row_model_word;
        for (i = 0; i < 32; i++) {
            OptionsNode *row = &options_nodes[i];
            if (row->handle == -1) {
                s32 kind;
                s32 name;
                s32 node;
                s32 flags;

                memcpy(row->mat, identity, sizeof identity);
                kind = row->kind;
                name = pp_res_record_find_by_name(NAT_AT(options_row_names, kind), 0, (s8)(lang.language - 1), 1);
                flags = (kind == 0 || kind == 1 || kind == 2) ? 270336 : 0;
                node = scene_node_create(name, row_xform(row), -1, flags);
                row->handle = node;
                NAT_AT(models, node).v3C = (u32)row_model_word;
            }
        }
        pp_scene_node_tex_set((s16)options_nodes[28].handle, named_texture(options_tex_cursor), -1);
        pp_scene_node_tex_set((s16)options_nodes[29].handle, named_texture(options_tex_b1), -1);
        memcpy(options_nodes[29].mat, identity, sizeof identity);
        arrow_tilt = options_arrow_tilt;
        mat3_tilt_x(arrow_tilt, (f32 (*)[3])(options_nodes[29].mat));
        arrow_y = options_arrow_y;
        options_nodes[29].pos[1] = arrow_y;
        options_nodes[29].pos[2] = 1.0e2f;
        options_nodes[29].pos[0] = options_arrow_left_x;
        mat3_scale((const f32 (*)[3])options_nodes[29].mat, (f32 (*)[3])options_nodes[29].mat, 0.5f);
        memcpy(options_nodes[30].mat, identity, sizeof identity);
        mat3_tilt_x(arrow_tilt, (f32 (*)[3])(options_nodes[30].mat));
        options_nodes[30].pos[1] = arrow_y;
        options_nodes[30].pos[2] = 1.0e2f;
        options_nodes[30].pos[0] = options_arrow_right_x;
        pp_scene_node_tex_set((s16)options_nodes[31].handle, named_texture(options_tex_button_title), -1);
        memcpy(options_nodes[31].mat, identity, sizeof identity);
        mat3_tilt_x(arrow_tilt, (f32 (*)[3])(options_nodes[31].mat));
        options_nodes[31].pos[1] = 115.0f;
        options_nodes[31].pos[0] = 0.0f;
        options_nodes[31].pos[2] = 2.0e2f;
        options_menu.list_mode = 1;
        options_menu.snap = 1;
        pp_view_records_reset_all();
        blit = pp_NewMultiBlit(0, 0, &options_list_blit, 1);
    } else {
        {
            /* In a race (OPTIONS from the pause menu) the word is the float of a live effect record (0x4404D234 at the first pause of a 1P race on
             * TRACK 1), no pad index: the original's read lands outside the four pad records, and the reference (main c6757b7a) leaves the flag 0
             * there (tools/playable/scripts/coverage/pause_options.txt, per field). A pad index reads that pad's record. */
            s32 pad = player0_pad();

            options_menu.controller_removed = (s8)((u32)pad < 4u ? NAT_AT(pads, pad).connected == 0 : 0);
        }
        nat_text_lock_take();
        pp_text_font_set(13);
        nat_text_lock_give();
        pp_options_title_box_place();
        list_y = (s16)(pp_text_line_height() * 2 + 10);
        nat_text_lock_take();
        pp_text_font_set(11);
        nat_text_lock_give();
        pp_ui_box_create(40, list_y - 4, 280, pp_text_line_height() * options_list.visible_rows + list_y + 4, 176, 0, 0, 0);
        blit = pp_NewMultiBlit(0, 0, &options_page_blit, 1);
    }
    options_menu.blit = blit;
    controller_and_player_input_clear();
    options_menu.built = 1;
}

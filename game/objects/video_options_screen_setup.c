/*
 * video_options_screen_setup — builds the HUD name panel and its scene nodes.
 *
 * Sets options_sync and runs video_options_names_layout for the layout. If any bit of 0x7C03FFFE (the race and in-race menu states) is set in gstate it calls
 * view_frame_quads_create, creates scene nodes for the 12 records of video_nodes that have none, sets textures and tilted matrices on three of them,
 * calls view_records_reset_all and creates a multi-blit from the list at video_options_blits; otherwise it creates the multi-blit from the second
 * list. It then copies the screen offsets into video_options, runs controller_and_player_input_clear, advances video_options.selected_row to the next
 * nonzero entry of video_options_slot_active[4] and clears the panel state bytes.
 *
 * ROM: 0x800B8820 (1012 bytes)
 * Native: the 12 records are video_nodes[] (spec: kind, scene node, matrix, position), the panel state is video_options. The matrix copies, the
 * tilt and scale and the scene-node calls take the members' addresses; the out slot of MBOX_FindTexture_Err is a local that is not
 * read back. The two lists the multi-blits are made from are the halves of video_options_blits (BlitDescriptor x 2 each); video_options.multiblit is the Blit pointer pp_NewMultiBlit returns; the texture names are strings.
 * view_frame_quads_create is a direct call.
 *
 */
#include "native/array_bounds.h"
#include "hud/blit_native.h"
void pp_view_records_reset_all(void);
void pp_video_options_names_layout(void);
void *pp_MBOX_FindTexture_Err(const char *name, s16 *out, s8 lo, s8 hi, s32 err);
s32 scene_node_create(s32 id, Xform *object, s16 parent, s32 flags);
s32 pp_res_record_find_by_name(const u8 *name, s8 first, s8 last, s8 complain);
void controller_and_player_input_clear(void);
void mat3_scale(const f32 (*src)[3], f32 (*dst)[3], f32 scale);
void mat3_tilt_x(f32 angle, f32 (*uv)[3]);
void pp_scene_node_tex_set(s16 node_index, NlTexture *tex, s32 word);

static const f32 identity[9] = { 1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f };   /* the 3x3 identity the ROM keeps at c_identity */
#define VIDEO_HUD_MASK 0x7C03FFFEu    /* the gstate bits that select the full panel (the mask of video_options_screen and the other options screens) */
#define VIDEO_LIST_FULL 0   /* video_options_blits: the two blit lists of the multi-blit (the full panel, then the small one), back to back */
#define VIDEO_LIST_SMALL 2
/* the record names of the nine panel kinds */
static const u8 *const panel_record_names[9] = {
    (const u8 *)"BUTTON_S3G1", (const u8 *)"BUTTON_S1G1", (const u8 *)"BUTTON_S2G1", (const u8 *)"CURSORG1", (const u8 *)"AB_BUTTONG1",
    (const u8 *)"ARROW_BGG1", (const u8 *)"ARROW_FGG1", (const u8 *)"BAR_BGG1", (const u8 *)"BAR_FGG1"
};
#define VIDEO_TEX_A "CURSOR"          /* texture names of three of the panel's nodes */
#define VIDEO_TEX_B "B1"
#define VIDEO_TEX_C "BUTTON_TITLE"

void pp_video_options_screen_setup(void);
void pp_view_frame_quads_create(void);

void pp_video_options_screen_setup(void)
{
    s32 k;
    u32 keep;
    s32 id;
    s32 flags;
    s32 v1;
    s32 s;
    f32 ang;
    s32 idx;
    VideoNode *rec;

    options_sync.synced = 1;
    pp_video_options_names_layout();
    if (gstate & VIDEO_HUD_MASK) {
        pp_view_frame_quads_create();
        keep = video_node_color;
        for (k = 0; k < 12; k++) {
            rec = &video_nodes[k];
            if (rec->node == -1) {
                memcpy(&rec->mat[0], identity, sizeof identity);
                s = pp_res_record_find_by_name(ARRAY_AT(panel_record_names, rec->kind), 0, (s8)(lang.language - 1), 1);
                v1 = rec->kind;
                flags = v1 == 0 || v1 == 1 || v1 == 2 ? 270336 : 0;
                id = scene_node_create(s, &rec->mat[0], -1, flags);
                rec->node = id;
                ARRAY_AT(models, id).v3C = keep;
            }
        }
        pp_scene_node_tex_set((s32)(s16)video_nodes[8].node, pp_MBOX_FindTexture_Err(VIDEO_TEX_A, &(s16){0}, 0, (s32)(s8)(lang.language - 1), 1), -1);
        pp_scene_node_tex_set((s32)(s16)video_nodes[9].node, pp_MBOX_FindTexture_Err(VIDEO_TEX_B, &(s16){0}, 0, (s32)(s8)(lang.language - 1), 1), -1);
        memcpy(&video_nodes[9].mat[0], identity, sizeof identity);
        ang = video_panel_tilt;
        mat3_tilt_x(ang, (f32 (*)[3])(&video_nodes[9].mat[0]));
        video_nodes[9].pos[1] = video_pair_pos_y;
        video_nodes[9].pos[2] = 1.0e2f;
        video_nodes[9].pos[0] = video_node9_pos_x;
        mat3_scale((const f32 (*)[3])(&video_nodes[9].mat[0]), (f32 (*)[3])(&video_nodes[9].mat[0]), 0.5f);
        memcpy(&video_nodes[10].mat[0], identity, sizeof identity);
        mat3_tilt_x(ang, (f32 (*)[3])(&video_nodes[10].mat[0]));
        video_nodes[10].pos[1] = video_pair_pos_y;
        video_nodes[10].pos[2] = 1.0e2f;
        video_nodes[10].pos[0] = video_node10_pos_x;
        pp_scene_node_tex_set((s32)(s16)video_nodes[11].node, pp_MBOX_FindTexture_Err(VIDEO_TEX_C, &(s16){0}, 0, (s32)(s8)(lang.language - 1), 1), -1);
        memcpy(&video_nodes[11].mat[0], identity, sizeof identity);
        mat3_tilt_x(ang, (f32 (*)[3])(&video_nodes[11].mat[0]));
        video_nodes[11].pos[1] = 115.0f;
        video_nodes[11].pos[0] = 0.0f;
        video_nodes[11].pos[2] = 2.0e2f;
        video_options.rows_built = 1;
        video_options.snap_rows = 1;
        pp_view_records_reset_all();
        video_options.multiblit = pp_NewMultiBlit(0, 0, &video_options_blits[VIDEO_LIST_FULL], 2);
    } else {
        video_options.multiblit = pp_NewMultiBlit(0, 0, &video_options_blits[VIDEO_LIST_SMALL], 2);
    }
    video_options.y_offset = options.screen_y_offset;
    video_options.x_offset = options.screen_x_offset;
    controller_and_player_input_clear();
    idx = video_options.selected_row;
    if (ARRAY_AT(video_options_slot_active, idx).active == 0) {
        do {
            idx++;
        } while (idx < 4 && ARRAY_AT(video_options_slot_active, idx).active == 0);
        video_options.selected_row = idx < 4 ? idx : 0;
    }
    video_options.countdown_box_on = 0;
    video_options.confirm_box_on_flags[1] = 0;
    video_options.swap_rows = 0;
    video_options.leave_code = 0;
    video_options.open = 1;
}

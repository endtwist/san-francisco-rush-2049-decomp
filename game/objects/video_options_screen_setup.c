/*
 * video_options_screen_setup — builds the HUD name panel and its scene nodes.
 *
 * Sets 0x80117428 and runs video_options_names_layout for the layout. If any bit of
 * 0x7BFFFFFE is set in the HUD flags 0x801174B4 it calls view_frame_quads_create,
 * creates scene nodes for the 12 records (64 bytes at 0x8011A994) that have
 * none, sets textures and tilted matrices on three of them, calls
 * view_records_reset_all and creates a multi-blit from the list at 0x8011ACA0;
 * otherwise it creates the multi-blit from 0x8011ACE8. It then copies two
 * bytes into 0x8011AD4C and 0x8011AD50, runs 0x800B6138, advances the index
 * 0x8011AD44 to the next nonzero entry of 0x8011AD40[4] and clears the panel
 * state bytes.
 *
 * ROM: 0x800B8820 (1012 bytes)
 * Native: the 12 records are video_nodes[] (spec: kind, scene node, matrix, position), the panel state is video_options. The matrix copies, the
 * tilt and scale, the texture and scene-node calls are registry calls on addresses (nat_map_n64 of the members); the out slot of
 * MBOX_FindTexture_Err is the frame slot of the unconverted port (24-byte frame, offset 0; audio/nat_frame.h) and is not read back. The ROM
 * lists the multi-blits are made from (0x8011ACA0, 0x8011ACE8) and the texture names (0x8012268C, 0x80122694, 0x80122698) are passed by address.
 * view_frame_quads_create is a direct call.
 *
 * dc-direct: 0x800B8374=objects/view_frame_quads_create.c
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "audio/nat_frame.h"
#include "rom_calls.h"
void pp_view_records_reset_all(void);
void pp_video_options_names_layout(void);
void *pp_MBOX_FindTexture_Err(const char *name, s16 *out, s8 lo, s8 hi, s32 err);
s32 scene_node_create(s32 id, u32 object, s16 parent, s32 flags);
#undef controller_and_player_input_clear
void controller_and_player_input_clear(void);
#undef mat3_scale
void mat3_scale(const f32 (*src)[3], f32 (*dst)[3], f32 scale);
#undef mat3_tilt_x
void mat3_tilt_x(f32 angle, f32 (*uv)[3]);
void pp_scene_node_tex_set(s16 node_index, s32 value, s32 word);

static const f32 identity[9] = { 1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f };   /* the 3x3 identity the ROM keeps at 0x8011418C */
#define VIDEO_HUD_MASK 0x7BFFFFFEu    /* the HUD flag bits that select the full panel */
#define VIDEO_LIST_FULL 0x8011ACA0u   /* ROM blit lists of the multi-blit */
#define VIDEO_LIST_SMALL 0x8011ACE8u
#define VIDEO_TEX_A 0x8012268Cu       /* ROM strings: texture names of three of the panel's nodes */
#define VIDEO_TEX_B 0x80122694u
#define VIDEO_TEX_C 0x80122698u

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
    u32 out;

    options_80117428.synced = 1;
    pp_video_options_names_layout();
    out = nat_map_n64(NAT_FRAME_SLOT(24, 0));
    if (gstate & VIDEO_HUD_MASK) {
        pp_view_frame_quads_create();
        keep = unk_8011AD88;
        for (k = 0; k < 12; k++) {
            rec = &video_nodes[k];
            if (rec->node == -1) {
                memcpy(&rec->mat[0], identity, sizeof identity);
                s = res_record_find_by_name(NAT_AT(arr_8011A970, rec->kind), 0, (s32)(s8)(lang.unk_0_0 - 1), 1);
                v1 = rec->kind;
                flags = v1 == 0 || v1 == 1 || v1 == 2 ? 270336 : 0;
                id = scene_node_create(s, nat_map_n64(&rec->mat[0]), -1, flags);
                rec->node = id;
                NAT_AT(models, id).v3C = keep;
            }
        }
        pp_scene_node_tex_set((s32)(s16)video_nodes[8].node, nat_map_n64(pp_MBOX_FindTexture_Err((const char *)nat_ptr(VIDEO_TEX_A), &(s16){0}, 0, (s32)(s8)(lang.unk_0_0 - 1), 1)), -1);
        pp_scene_node_tex_set((s32)(s16)video_nodes[9].node, nat_map_n64(pp_MBOX_FindTexture_Err((const char *)nat_ptr(VIDEO_TEX_B), &(s16){0}, 0, (s32)(s8)(lang.unk_0_0 - 1), 1)), -1);
        memcpy(&video_nodes[9].mat[0], identity, sizeof identity);
        ang = unk_80123DE4;
        mat3_tilt_x(ang, (f32 (*)[3])(&video_nodes[9].mat[0]));
        video_nodes[9].pos[1] = unk_80123DE8;
        video_nodes[9].pos[2] = 1.0e2f;
        video_nodes[9].pos[0] = unk_80123DEC;
        mat3_scale((const f32 (*)[3])(&video_nodes[9].mat[0]), (f32 (*)[3])(&video_nodes[9].mat[0]), 0.5f);
        memcpy(&video_nodes[10].mat[0], identity, sizeof identity);
        mat3_tilt_x(ang, (f32 (*)[3])(&video_nodes[10].mat[0]));
        video_nodes[10].pos[1] = unk_80123DE8;
        video_nodes[10].pos[2] = 1.0e2f;
        video_nodes[10].pos[0] = unk_80123DF0;
        pp_scene_node_tex_set((s32)(s16)video_nodes[11].node, nat_map_n64(pp_MBOX_FindTexture_Err((const char *)nat_ptr(VIDEO_TEX_C), &(s16){0}, 0, (s32)(s8)(lang.unk_0_0 - 1), 1)), -1);
        memcpy(&video_nodes[11].mat[0], identity, sizeof identity);
        mat3_tilt_x(ang, (f32 (*)[3])(&video_nodes[11].mat[0]));
        video_nodes[11].pos[1] = 115.0f;
        video_nodes[11].pos[0] = 0.0f;
        video_nodes[11].pos[2] = 2.0e2f;
        video_options.rows_built = 1;
        video_options.snap_rows = 1;
        pp_view_records_reset_all();
        video_options.multiblit = NewMultiBlit(0, 0, VIDEO_LIST_FULL, 2);
    } else {
        video_options.multiblit = NewMultiBlit(0, 0, VIDEO_LIST_SMALL, 2);
    }
    video_options.y_offset = options.screen_y_offset;
    video_options.x_offset = options.screen_x_offset;
    controller_and_player_input_clear();
    idx = video_options.selected_row;
    if (NAT_AT(video_options_slot_active, idx).active == 0) {
        for (;;) {
            idx++;
            video_options.selected_row = idx;
            if (idx >= 4) {
                video_options.selected_row = 0;
                break;
            }
            if (video_options_slot_active[idx].active != 0)
                break;
        }
    }
    video_options.adjust_on_1B8 = 0;
    video_options.adjust_on_1BB[1] = 0;
    video_options.swap_rows = 0;
    video_options.leave_code = 0;
    video_options.open = 1;
}

PPRet pp_thunk_video_options_screen_setup(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_video_options_screen_setup();
    return r;
}
const PPPortInfo pp_info_video_options_screen_setup = { "video_options_screen_setup", 0x800B8820u, "", 'v', 32, pp_thunk_video_options_screen_setup, 'g' };

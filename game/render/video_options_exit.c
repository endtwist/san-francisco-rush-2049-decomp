/*
 * video_options_exit — closes the VIDEO options screen.
 *
 * Closes the VIDEO options screen, if it is open (video_options.open).
 * Calls visual_objects_update with action 1, frees the scene nodes of the twelve
 * VideoNode records (handle at +4, reset to -1), clears video_options.rows_built,
 * clears the sound handles, clears video_options.title_box, removes the blit
 * video_options.multiblit if there is one, calls 0x800B557C, and clears
 * unk_8011AD38 and video_options.open.
 *
 * ROM: 0x800B5688 (196 bytes)
 * Native: the twelve records are video_nodes[] (VideoNode), the screen's flags are members of video_options; the callees are direct calls; the blit is the address word video_options.multiblit holds (NewMultiBlit stores it from the registry).
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"

void pp_video_options_exit(void);
void pp_visual_objects_update(s32 action);
void scene_node_free(s16 index, s32 free_children, s32 free_siblings);
void pp_ui_boxes_release_all(s32 all);
void RemoveBlit(Blit *blit);
void pp_view_frame_quads_free(void);

void pp_video_options_exit(void)
{
    s32 i;

    if (video_options.open == 0)
        return;
    pp_visual_objects_update(1);
    for (i = 0; i < 12; i++) {
        if (video_nodes[i].node != -1) {
            scene_node_free((s16)video_nodes[i].node, 0, 0);
            video_nodes[i].node = -1;
        }
    }
    video_options.rows_built = 0;
    pp_ui_boxes_release_all(0);
    video_options.title_box = 0;
    if (video_options.multiblit != 0) {
        RemoveBlit((Blit *)nat_map_host((u32)video_options.multiblit));
        video_options.multiblit = 0;
    }
    pp_view_frame_quads_free();
    unk_8011AD38 = 0;
    video_options.open = 0;
}

PPRet pp_thunk_video_options_exit(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_video_options_exit();
    return r;
}
const PPPortInfo pp_info_video_options_exit = { "video_options_exit", 0x800B5688u, "", 'v', 32, pp_thunk_video_options_exit, 'g' };

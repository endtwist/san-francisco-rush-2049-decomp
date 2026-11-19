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
 * Native: the twelve records are video_nodes[] (VideoNode), the screen's flags are members of video_options; the callees take scene node ids and the blit id as they did.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "rom_calls.h"

void pp_video_options_exit(void);

void pp_video_options_exit(void)
{
    s32 i;

    if (video_options.open == 0)
        return;
    visual_objects_update(1);
    for (i = 0; i < 12; i++) {
        if (video_nodes[i].node != -1) {
            scene_node_free((s16)video_nodes[i].node, 0, 0);
            video_nodes[i].node = -1;
        }
    }
    video_options.rows_built = 0;
    ui_boxes_release_all(0);
    video_options.title_box = 0;
    if (video_options.multiblit != 0) {
        RemoveBlit(video_options.multiblit);
        video_options.multiblit = 0;
    }
    view_frame_quads_free();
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

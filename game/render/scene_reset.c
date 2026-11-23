/*
 * scene_reset — resets the scene graph counters and root.
 *
 * Resets the scene graph state: zeroes the node count (0x80156990) and four
 * other counters (0x80156CE0, 0x801613AC, 0x80156BAC, 0x801613B4), sets the root
 * chain head 0x8015B254 to -1, calls 0x800A5A40 to set the full-screen view,
 * sets 0x801613B8 to 1.0, clears the u16 at 0x80140618 and points 0x801406B8 at
 * 0x8011EA18.
 *
 * Native form: the pointed-to record is default_view (spec ViewRecord) and the word at 0x801406B8 is a typed pointer to it.
 *
 * ROM: 0x800A5B3C (116 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
void viewport_fullscreen_set(void);

void pp_scene_reset(void);

void pp_scene_reset(void)
{
    scene_node_count = 0;
    scene_misc_state.bbox_slot_count = 0;
    ui_sprite_list.sprite_count = 0;
    xform_count = 0;
    prim_pool.count = 0;
    scene.root = -1;
    viewport_fullscreen_set();
    scene_scale.view_scale = 1.0f;
    viewport_lights_layout = 0;
    viewport_ptr = &default_view;
}

PPRet pp_thunk_scene_reset(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_scene_reset();
    return r;
}
const PPPortInfo pp_info_scene_reset = { "scene_reset", 0x800A5B3Cu, "", 'v', 32, pp_thunk_scene_reset, 'g' };

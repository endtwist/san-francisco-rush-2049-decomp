/*
 * scene_node_color_set — stores a colour word in a scene node.
 *
 * Copies the 32-bit value at *src into offset 0x3C of scene node idx
 * (68-byte records at 0x8012E700). scene_node_color2_set writes offset 0x40.
 *
 * ROM: 0x8008E06C (44 bytes)
 */
#include "pp_rt.h"

void pp_scene_node_color_set(s16 arg0, u32 arg1);

void pp_scene_node_color_set(s16 arg0, u32 arg1)
{
    {
        pp_st_s32(0x8012E73Cu + (u32)(arg0 * 68) * 1u, pp_ld_s32(arg1));
    }
}

PPRet pp_thunk_scene_node_color_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_scene_node_color_set((s16)a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_scene_node_color_set = { "scene_node_color_set", 0x8008E06Cu, "ii", 'v', 32, pp_thunk_scene_node_color_set, 'g' };

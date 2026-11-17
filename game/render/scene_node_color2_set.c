/*
 * scene_node_color2_set — stores a second colour word in a scene node.
 *
 * Copies the 32-bit value at *src into offset 0x40 of scene node idx
 * (68-byte records at 0x8012E700). scene_node_color_set writes offset 0x3C.
 *
 * ROM: 0x80092BC8 (44 bytes)
 */
#include "pp_rt.h"

void pp_scene_node_color2_set(s16 arg0, u32 arg1);

void pp_scene_node_color2_set(s16 arg0, u32 arg1)
{
    {
        pp_st_s32((u32)(arg0 * 68) + 2148728832u + (u32)-6336 * 1u, pp_ld_s32(arg1));
    }
}

PPRet pp_thunk_scene_node_color2_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_scene_node_color2_set((s16)a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_scene_node_color2_set = { "scene_node_color2_set", 0x80092BC8u, "ii", 'v', 32, pp_thunk_scene_node_color2_set, 'g' };

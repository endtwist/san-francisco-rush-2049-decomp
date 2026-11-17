/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : scene_node_color_set
 *   ROM addr : 0x8008E06C   size: 44 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_8008E06C.c (byte-matched; lock src/blob/func_8008E06C.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/render/scene_node_color_set.c (see docs/058). */
#include "pp_rt.h"

void pp_scene_node_color_set(s16 arg0, u32 arg1);

/* scene_node_color_set @ 0x8008E06C: mechanically ported by port.py */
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

/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : scene_node_color2_set
 *   ROM addr : 0x80092BC8   size: 44 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_80092BC8.c (byte-matched; lock src/blob/func_80092BC8.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/render/scene_node_color2_set.c (see docs/058). */
#include "pp_rt.h"

void pp_scene_node_color2_set(s16 arg0, u32 arg1);

/* scene_node_color2_set @ 0x80092BC8: mechanically ported by port.py */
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

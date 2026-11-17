/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : scene_node_last_sibling
 *   ROM addr : 0x8008E144   size: 88 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_8008E144.c (byte-matched; lock src/blob/func_8008E144.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/render/scene_node_last_sibling.c (see docs/058). */
#include "pp_rt.h"

s16 pp_scene_node_last_sibling(s16 arg0);

/* scene_node_last_sibling @ 0x8008E144: mechanically ported by port.py */
s16 pp_scene_node_last_sibling(s16 arg0)
{
    {
        s16 temp_v1;
        s16 var_v0;
        var_v0 = arg0;
loop_1:
        temp_v1 = var_v0;
        var_v0 = pp_ld_s16(0x8012E700u + (u32)(var_v0 * 68) * 1u + 24 * 1u);
        if (var_v0 >= 0)
            {
                if (var_v0 != arg0)
                    {
                        goto loop_1;
                    }
            }
        return temp_v1;
    }
}

PPRet pp_thunk_scene_node_last_sibling(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_scene_node_last_sibling((s16)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_scene_node_last_sibling = { "scene_node_last_sibling", 0x8008E144u, "i", 'i', 16, pp_thunk_scene_node_last_sibling, 'g' };

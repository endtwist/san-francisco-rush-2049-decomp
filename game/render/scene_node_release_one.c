/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : sound_call_minimal
 *   ROM addr : 0x80090254   size: 48 bytes   image: game (0x80086A50)
 *   subsystem: audio
 *   source   : SFRush2049-decomp/src/blob/sound_call_minimal.c (byte-matched; lock src/blob/sound_call_minimal.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/render/scene_node_release_one.c (see docs/058). */
#include "pp_rt.h"

void pp_scene_node_release_one(s16 arg0);

/* sound_call_minimal @ 0x80090254: mechanically ported by port.py */
void pp_scene_node_release_one(s16 arg0)
{
    {
        pp_call_v(0x80090088u, "iii", "scene_node_free", 3, pp_ai((u32)arg0), pp_ai(0), pp_ai(0));
    }
}

PPRet pp_thunk_scene_node_release_one(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_scene_node_release_one((s16)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_scene_node_release_one = { "scene_node_release_one", 0x80090254u, "i", 'v', 32, pp_thunk_scene_node_release_one, 'g' };

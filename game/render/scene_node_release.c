/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : sound_call_simple
 *   ROM addr : 0x80090228   size: 44 bytes   image: game (0x80086A50)
 *   subsystem: audio
 *   source   : SFRush2049-decomp/src/blob/sound_call_simple.c (byte-matched; lock src/blob/sound_call_simple.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/render/scene_node_release.c (see docs/058). */
#include "pp_rt.h"

void pp_scene_node_release(s16 arg0, s32 arg1);

/* sound_call_simple @ 0x80090228: mechanically ported by port.py */
void pp_scene_node_release(s16 arg0, s32 arg1)
{
    {
        pp_call_v(0x80090088u, "iii", "scene_node_free", 3, pp_ai((u32)arg0), pp_ai((u32)arg1), pp_ai(0));
    }
}

PPRet pp_thunk_scene_node_release(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_scene_node_release((s16)a[0].v.i, (s32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_scene_node_release = { "scene_node_release", 0x80090228u, "ii", 'v', 32, pp_thunk_scene_node_release, 'g' };

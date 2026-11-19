/*
 * scene_node_color2_set — stores a second colour word in a scene node.
 *
 * Copies the 32-bit value at *src into offset 0x40 of scene node node_index
 * (68-byte records at 0x8012E700). scene_node_color_set writes offset 0x3C.
 *
 * ROM: 0x80092BC8 (44 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat_bounds.h"
#include "native/nat_thunk.h"

void pp_scene_node_color2_set(s16 node_index, const s32 *src);

void pp_scene_node_color2_set(s16 node_index, const s32 *src)
{
    NAT_AT(models, node_index).texture1 = (u32)*src;
}

PPRet pp_thunk_scene_node_color2_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    s32 value = (s32)nt_rd32(a[1].v.i);
    pp_scene_node_color2_set((s16)a[0].v.i, &value);
    return r;
}
const PPPortInfo pp_info_scene_node_color2_set = { "scene_node_color2_set", 0x80092BC8u, "ii", 'v', 32, pp_thunk_scene_node_color2_set, 'g' };

/*
 * scene_node_color_set — stores a colour word in a scene node.
 *
 * Copies the 32-bit value at *src into offset 0x3C of scene node idx
 * (68-byte records at 0x8012E700). scene_node_color2_set writes offset 0x40.
 *
 * ROM: 0x8008E06C (44 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"

void scene_node_color_set(s16 index, const u32 *color);

void scene_node_color_set(s16 index, const u32 *color)
{
    NAT_AT(models, index).v3C = *color;
}

PPRet pp_thunk_scene_node_color_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    scene_node_color_set((s16)a[0].v.i, (const u32 *)nat_ptr(a[1].v.i));
    return r;
}
const PPPortInfo pp_info_scene_node_color_set = { "scene_node_color_set", 0x8008E06Cu, "ii", 'v', 32, pp_thunk_scene_node_color_set, 'g' };

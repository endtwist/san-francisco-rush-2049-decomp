/*
 * scene_node_color2_set — stores a second colour word in a scene node.
 *
 * Copies the 32-bit value at *src into the texture1 word of scene node node_index (an entry of models). scene_node_color_set writes the colour word
 * (v3C).
 *
 * ROM: 0x80092BC8 (44 bytes)
 */
#include "native/types.h"
#include "native/nat_bounds.h"

void pp_scene_node_color2_set(s16 node_index, const s32 *src);

void pp_scene_node_color2_set(s16 node_index, const s32 *src)
{
    NAT_AT(models, node_index).texture1 = (u32)*src;
}

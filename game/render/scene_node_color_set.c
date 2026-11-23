/*
 * scene_node_color_set — stores a colour word in a scene node.
 *
 * Copies the 32-bit value at *src into offset 0x3C of scene node idx
 * (the scene-node pool). scene_node_color2_set writes offset 0x40.
 *
 * ROM: 0x8008E06C (44 bytes)
 */
#include "native/types.h"
#include "native/nat_bounds.h"

void scene_node_color_set(s16 index, const u32 *color);

void scene_node_color_set(s16 index, const u32 *color)
{
    NAT_AT(models, index).v3C = *color;
}

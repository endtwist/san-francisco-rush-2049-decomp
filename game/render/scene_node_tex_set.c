/*
 * scene_node_tex_set — sets one or all of a scene node's texture words.
 *
 * Sets a texture word of scene node `node_index`. With `word` < 0 the value `value` is
 * stored in all four texture pointers (tex[], +0x20..+0x2C of the node); otherwise only in
 * entry number `word`. The value is the texture record (NULL: none).
 *
 * ROM: 0x8008D870 (104 bytes)
 */
#include "native/types.h"
#include "native/nat_bounds.h"

void pp_scene_node_tex_set(s16 node_index, NlTexture *tex, s32 word);

void pp_scene_node_tex_set(s16 node_index, NlTexture *tex, s32 word)
{
    ModelRec *node = &NAT_AT(models, node_index);
    s32 i;

    if (word < 0) {
        for (i = 0; i < 4; i++)
            node->tex[i] = tex;
        return;
    }
    NAT_AT(node->tex, word) = tex;
}

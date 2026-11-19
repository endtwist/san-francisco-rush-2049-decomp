/*
 * scene_node_tex_set — sets one or all of a scene node's texture words.
 *
 * Sets a texture word of scene node `node_index`. With `word` < 0 the value `value` is
 * stored in all four words at +0x20..+0x2C of the node; otherwise only in word
 * number `word` of that block.
 *
 * ROM: 0x8008D870 (104 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat_bounds.h"

void pp_scene_node_tex_set(s16 node_index, s32 value, s32 word);

/* ModelRec.w28_1C[k] is N64 +0x1C + 4k, so the texture words +0x20..+0x2C are elements 1..4. */
#define TEX_WORD0 1

void pp_scene_node_tex_set(s16 node_index, s32 value, s32 word)
{
    ModelRec *node = &NAT_AT(models, node_index);
    s32 i;

    if (word < 0) {
        for (i = 0; i < 4; i++)
            node->w28_1C[TEX_WORD0 + i] = value;
        return;
    }
    NAT_AT(node->w28_1C, TEX_WORD0 + word) = value;
}

PPRet pp_thunk_scene_node_tex_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_scene_node_tex_set((s16)a[0].v.i, (s32)a[1].v.i, (s32)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_scene_node_tex_set = { "scene_node_tex_set", 0x8008D870u, "iii", 'v', 32, pp_thunk_scene_node_tex_set, 'g' };

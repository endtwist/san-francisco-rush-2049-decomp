/*
 * scene_node_link — appends a scene node to a parent's child chain or to the root chain.
 *
 * Appends scene node `a` to a child chain. With a parent b >= 0 it becomes the
 * last child of b (the first one if b has none). With b < 0 it goes at the end
 * of the root chain whose first node index is the s16 at 0x8015B254. The end of
 * a chain is found with scene_node_last_sibling.
 *
 * ROM: 0x8008E19C (208 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "scene_native.h"
#include "rom_calls.h"
#undef scene_node_link   /* rom_calls.h names the registry call; this file defines the function */

void scene_node_link(s16 node, s16 parent);

void scene_node_link(s16 node, s16 parent)
{
    if (parent < 0) {
        if (scene.root < 0)
            scene.root = node;
        else
            SCENE_NODE((s16)scene_node_last_sibling(scene.root)).sibling = node;
    } else {
        ModelRec *p = &SCENE_NODE(parent);

        if (p->child == -1)
            p->child = node;
        else
            SCENE_NODE((s16)scene_node_last_sibling(p->child)).sibling = node;
    }
}

PPRet pp_thunk_scene_node_link(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    scene_node_link((s16)a[0].v.i, (s16)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_scene_node_link = { "scene_node_link", 0x8008E19Cu, "ii", 'v', 32, pp_thunk_scene_node_link, 'g' };

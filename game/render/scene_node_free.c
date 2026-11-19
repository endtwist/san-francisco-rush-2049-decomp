/*
 * scene_node_free — frees a scene node, optionally with its children and later siblings.
 *
 * Arguments: node index, free-children flag, free-siblings flag. Later
 * siblings (+24) are freed first (recursively, children and siblings
 * included), then the first child chain (+22). The node is then unlinked: if
 * it is some node's first child that node takes over its sibling; otherwise
 * if it is the scene root (0x8015B254) the root moves to its sibling;
 * otherwise the previous sibling's link skips it. Its id is set to 0xFFFF and
 * its links to -1, and when it was the last record the live count at
 * 0x80156990 shrinks past trailing free records.
 *
 * ROM: 0x80090088 (416 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "scene_native.h"
#include "rom_calls.h"
#undef scene_node_free   /* rom_calls.h names the registry call; this file defines the function */

void scene_node_free(s16 index, s32 free_children, s32 free_siblings);

void scene_node_free(s16 index, s32 free_children, s32 free_siblings)
{
    ModelRec *node;
    s32 link;

    if (free_siblings) {
        node = &SCENE_NODE(index);
        if (node->sibling >= 0) {
            scene_node_free(node->sibling, 1, 1);
            node->sibling = -1;
        }
    }
    node = &SCENE_NODE(index);
    if (free_children) {
        if (node->child >= 0) {
            scene_node_free(node->child, 1, 1);
            node->child = -1;
        }
    }
    /* unlink: the node is a first child, the root, or a later sibling of some node */
    link = (s16)scene_node_find_parent(index);
    if (link >= 0) {
        SCENE_NODE(link).child = node->sibling;
    } else if (index == scene.root) {
        scene.root = node->sibling;
    } else {
        link = (s16)scene_node_find_prev(index);
        if (link >= 0)
            SCENE_NODE(link).sibling = node->sibling;
    }
    node->id = 0xFFFF;
    node->child = -1;
    node->sibling = -1;
    if (index + 1 == SCENE_NODE_COUNT) {
        /* the freed node was the last in use: the count shrinks past the free records below it */
        do {
            SCENE_NODE_COUNT--;
        } while (SCENE_NODE_COUNT > 0 && SCENE_NODE(SCENE_NODE_COUNT - 1).id == 0xFFFF);
    }
}

PPRet pp_thunk_scene_node_free(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    scene_node_free((s16)a[0].v.i, (s32)a[1].v.i, (s32)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_scene_node_free = { "scene_node_free", 0x80090088u, "iii", 'v', 32, pp_thunk_scene_node_free, 'g' };

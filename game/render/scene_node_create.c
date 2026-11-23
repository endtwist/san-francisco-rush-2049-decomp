/*
 * scene_node_create — allocates and initialises a scene node and links it under a parent.
 *
 * Arguments: key/id, owner (matrix) pointer, parent node and the flags word.
 * Takes the first free record (id 0xFFFF) of the 68-byte table at 0x8012E700,
 * growing the live count at 0x80156990 (and the high-water mark at 0x801569A8)
 * when the table has no gap. The node gets the flags, a zero second word, the
 * owner, scale 1.0 twice, the id, child / sibling / +0x1A links of -1 and
 * its 36 bytes from +0x1C zeroed, then is linked as the last child of
 * parent (scene_node_link). Returns the new node's index.
 *
 * ROM: 0x8008E26C (300 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "scene_native.h"
void scene_node_link(s16 node, s16 parent);   /* scene_node_link.c */

s32 scene_node_create(s32 id, Xform *object, s16 parent, s32 flags);

/* scene_node_create @ 0x8008E26C: `object` is the transform the node follows (the Xform embedded in the owner: a pool transform, a particle, an object, a menu row). Returns the node index. */
s32 scene_node_create(s32 id, Xform *object, s16 parent, s32 flags)
{
    ModelRec *node;
    s32 i;
    s32 k;

    for (i = 0; i < SCENE_NODE_COUNT; i++) {
        if (SCENE_NODE(i).id == 0xFFFF)
            break;
    }
    if (i == SCENE_NODE_COUNT)
        SCENE_NODE_COUNT++;
    if (gObjectMaxCount < SCENE_NODE_COUNT)
        gObjectMaxCount = SCENE_NODE_COUNT;
    node = &SCENE_NODE(i);
    node->flags = (u32)flags;
    node->lights = 0;
    node->obj = object;
    node->scaleA = 1.0f;
    node->scaleB = 1.0f;
    node->id = (u16)id;
    node->child = -1;
    node->sibling = -1;
    node->mode = -1;
    node->light = NULL;
    for (k = 0; k < 4; k++)
        node->tex[k] = NULL;
    node->rect = NULL;
    node->clip = NULL;
    node->pal = NULL;
    node->v3C = 0;
    scene_node_link((s16)i, parent);
    return (s16)i;
}

PPRet pp_thunk_scene_node_create(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)scene_node_create((s32)a[0].v.i, (Xform *)nat_map_host(a[1].v.i), (s16)a[2].v.i, (s32)a[3].v.i);
    return r;
}
const PPPortInfo pp_info_scene_node_create = { "scene_node_create", 0x8008E26Cu, "iiii", 'i', 32, pp_thunk_scene_node_create, 'g' };

/*
 * scene_native.h -- the scene-node pool as the native conversion of game/render sees it.
 *
 * The scene nodes are the ModelRec records of native/types.h (`models`, the 68-byte records at 0x8012E700, 61 of them: the
 * array ends where the next global starts). The count of nodes in use (one more than the highest used index) is the s32 at
 * 0x80156990 (`scene_node_count`); `scene.root` is the first node of the root chain. An index into the pool is tested
 * against the real length (nat_bounds.h): a node index outside the pool is a fault, not an access to the neighbouring global.
 */
#ifndef SCENE_NATIVE_H
#define SCENE_NATIVE_H
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"

#define SCENE_NODE(i) NAT_AT(models, i)
#define SCENE_NODE_COUNT (scene_node_count)   /* 0x80156990 */

/* The object record behind a node's object handle word (`obj`) is a transform: a 3x3 matrix at +0 and the position at +36. Its owner
 * differs (the transform pool, an effect object, a car part), and so does the native layout around it, so the handle stays an address
 * word and a component is reached where the address map puts it: the f32 at byte `off` of the record of `node`. */
static inline f32 *scene_node_obj_f32(s32 node, u32 off)
{
    return (f32 *)nat_map_host(SCENE_NODE(node).obj + off);
}

#endif

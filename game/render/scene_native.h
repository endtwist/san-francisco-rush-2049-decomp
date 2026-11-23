/*
 * scene_native.h -- the scene-node pool as the native conversion of game/render sees it.
 *
 * The scene nodes are the ModelRec records of native/types.h (`models`, the 68-byte records, 61 of them: the
 * array ends where the next global starts). The count of nodes in use (one more than the highest used index) is `scene_node_count`; `scene.root` is the first node of the root chain. An index into the pool is tested
 * against the real length (nat_bounds.h): a node index outside the pool is a fault, not an access to the neighbouring global.
 */
#ifndef SCENE_NATIVE_H
#define SCENE_NATIVE_H
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"

#define SCENE_NODE(i) NAT_AT(models, i)
#define SCENE_NODE_COUNT (scene_node_count)
#define SCENE_NODE_HIDDEN (1u << 31)   /* flags bit: the node is hidden in every view (the per-view bits are 8 to 11, mask << 8) */

/* The object record behind a node's object pointer (`obj`, an Xform) is a transform: a 3x3 matrix at +0 and the position at +36. Its owner
 * differs (the transform pool, an effect object, a car part, a row of a menu list), and so does the native layout around it: the models.obj
 * pointer is typed with the transform's own struct and every owner has the matrix and the position as consecutive floats; a component is
 * reached where the address map puts it (the harness registers the owners it reads), the f32 at byte `off` of the record of `node`. */
static inline f32 *scene_node_obj_f32(s32 node, u32 off)
{
    return (f32 *)nat_map_host(nat_map_n64(SCENE_NODE(node).obj) + off);
}

/* the twelve floats of the transform a node's obj points at (the 3x3 rotation, then the position) as a record of their own: each is read where the address
 * map puts it (see above), so the owner's layout around them does not matter */
static inline void xform_copy(const Xform *obj, f32 out[12])
{
    u32 base = nat_map_n64(obj);
    s32 i;

    for (i = 0; i < 12; i++)
        out[i] = *(const f32 *)nat_map_host(base + 4u * (u32)i);
}

/* the position (+36, three floats) of the transform a node's obj points at: the f32 at byte 36 + 4 * axis of the record `obj` names (see above) */
static inline f32 xform_pos(const Xform *obj, s32 axis)
{
    return *(const f32 *)nat_map_host(nat_map_n64(obj) + 36u + 4u * (u32)axis);
}

#endif

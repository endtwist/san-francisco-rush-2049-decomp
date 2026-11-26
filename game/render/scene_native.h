/*
 * scene_native.h -- the scene-node pool as the native conversion of game/render sees it.
 *
 * The scene nodes are the ModelRec records of native/types.h (`models`, the 68-byte records, 61 of them: the
 * array ends where the next global starts). The count of nodes in use (one more than the highest used index) is `scene_node_count`; `scene.root` is the first node of the root chain. An index into the pool is tested
 * against the real length (nat_bounds.h): a node index outside the pool is a fault, not an access to the neighbouring global.
 */
#ifndef SCENE_NATIVE_H
#define SCENE_NATIVE_H
#include <string.h>
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"

#define SCENE_NODE(i) NAT_AT(models, i)
#define SCENE_NODE_COUNT (scene_node_count)
#define SCENE_NODE_HIDDEN (1u << 31)   /* flags bit: the node is hidden in every view (the per-view bits are 8 to 11, mask << 8) */

/* The object record behind a node's object pointer (`obj`) is a transform, the Xform of native/types.h: a 3x3 matrix (m, 9 floats) and the position
 * (pos_x, pos_y, pos_z). Its owner differs (the transform pool, an effect object, a car part, a row of a menu list), and the pointer is typed with
 * the transform's own struct whichever it is. A node with no object is a fault. */
static inline Xform *scene_node_xform(s32 node)
{
    Xform *xform = SCENE_NODE(node).obj;

    if (xform == NULL)
        pp_fault("scene node has no transform", (u32)node);
    return xform;
}

/* the f32 at byte `off` (0 to 44, a multiple of 4) of the transform of `node`: the matrix at 0 to 32, the position at 36, 40 and 44 */
static inline f32 *scene_node_obj_f32(s32 node, u32 off)
{
    Xform *xform = scene_node_xform(node);

    switch (off) {
    case 36: return &xform->pos_x;
    case 40: return &xform->pos_y;
    case 44: return &xform->pos_z;
    default:
        if (off % 4u != 0 || off > 32)
            pp_fault("scene node transform offset out of range", off);
        return &xform->m[off / 4u];
    }
}

/* the twelve floats of a transform (the 3x3 rotation, then the position) as a record of their own */
static inline void xform_copy(const Xform *obj, f32 out[12])
{
    s32 i;

    for (i = 0; i < 9; i++)
        out[i] = obj->m[i];
    out[9] = obj->pos_x;
    out[10] = obj->pos_y;
    out[11] = obj->pos_z;
}

/* the position component `axis` (0 x, 1 y, 2 z) of a transform */
static inline f32 xform_pos(const Xform *obj, s32 axis)
{
    switch (axis) {
    case 0: return obj->pos_x;
    case 1: return obj->pos_y;
    default: return obj->pos_z;
    }
}

/* The flags word of a node for the two callers that touch nothing else of it (scene_node_hide and scene_node_show, the modes that change only
 * this node). Node -1 is the "no node" handle: the original indexes the pool with it as with any other node, so its flags word is the word just
 * before models[0], which is steady_cam_pos[3].z (0x8012E6BC). The original sets and clears the hidden bits in that float's bit pattern; the
 * native code does the same on that member. Any other index outside the pool is a fault. */
static inline u32 scene_node_flags_get(s32 node)
{
    u32 bits;

    if (node == -1) {
        memcpy(&bits, &steady_cam_pos[3].z, sizeof bits);
        return bits;
    }
    return SCENE_NODE(node).flags;
}

static inline void scene_node_flags_put(s32 node, u32 bits)
{
    if (node == -1) {
        memcpy(&steady_cam_pos[3].z, &bits, sizeof bits);
        return;
    }
    SCENE_NODE(node).flags = bits;
}

#endif

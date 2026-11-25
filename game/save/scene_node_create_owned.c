/*
 * scene_node_create_owned — creates a scene node with its owner chosen from the arguments.
 *
 * Arguments are id, layer, parent, flags, row, col and dynamic. The owner is a freshly allocated transform (xform_alloc) when
 * dynamic is nonzero; otherwise, if col is -1, the fixed identity transform (and flag bit 128 is set); otherwise the entry of the
 * xform_owner table at (row / 13) * 12 + col. It then returns scene_node_create(id, owner, parent, ((layer << 8) ^ 0xF00) | flags),
 * the new node index. Callers store the result as a node handle.
 *
 * ROM: 0x800AF5E0 (176 bytes)
 */
#include "native/nat_idx.h"
#include "native/types.h"
s32 scene_node_create(s32 id, void *object, s16 parent, s32 flags);
Xform *pp_xform_alloc(void);   /* render/xform_alloc.c */

s32 scene_node_create_owned(s32 id, s16 layer, s16 parent, s32 flags, s16 row, s16 col, s32 dynamic);

/* the fixed owner: the identity matrix and a zero position */
Xform scene_identity_xform = { { 1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f }, 0.0f, 0.0f, 0.0f };

/* Entry `index` of the table of owners: 4 rows of 12 transform pointers (xform_owner, filled by fe_car_setup). */
static Xform *owner_table(s32 index)
{
    return xform_owner[NAT_IDX(index, 48) / 12].xf[index % 12];
}

s32 scene_node_create_owned(s32 id, s16 layer, s16 parent, s32 flags, s16 row, s16 col, s32 dynamic)
{
    Xform *owner;
    if (dynamic != 0) {
        owner = pp_xform_alloc();
    } else if (col == -1) {
        owner = &scene_identity_xform;
        flags = flags | 128;
    } else {
        owner = owner_table((row / 13) * 12 + col);
    }
    return scene_node_create(id, owner, parent, ((layer << 8) ^ 3840) | flags);
}

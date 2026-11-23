/*
 * sign_extend_call — scene_node_create with the index sign-extended to 16 bits.
 *
 * Calls scene_node_create(id, object, (s16)index, flags) and returns its result.
 * It exists because the original passes the third argument through a 16-bit sign
 * extension.
 *
 * ROM: 0x8008E398 (40 bytes)
 */
#include "native/types.h"
s32 scene_node_create(s32 id, Xform *object, s16 parent, s32 flags);   /* render/scene_node_create.c */

s32 pp_sign_extend_call(s32 id, Xform *object, s32 index, u32 flags);

/* Calls scene_node_create(id, object, index, flags) with the index sign-extended from 16 bits and returns its result. */
s32 pp_sign_extend_call(s32 id, Xform *object, s32 index, u32 flags)
{
    return scene_node_create(id, object, (s16)index, (s32)flags);
}

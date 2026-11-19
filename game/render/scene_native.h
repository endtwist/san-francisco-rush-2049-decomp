/*
 * scene_native.h -- the scene-node pool as the native conversion of game/render sees it.
 *
 * The scene nodes are the ModelRec records of native/types.h (`models`, the 68-byte records at 0x8012E700, 61 of them: the
 * array ends where the next global starts). The count of nodes in use (one more than the highest used index) is the s32 at
 * 0x80156990, a member of unk_801551EC; `scene.root` is the first node of the root chain. An index into the pool is tested
 * against the real length (nat_bounds.h): a node index outside the pool is a fault, not an access to the neighbouring global.
 */
#ifndef SCENE_NATIVE_H
#define SCENE_NATIVE_H
#include "native/types.h"
#include "native/nat_bounds.h"

#define SCENE_NODE(i) NAT_AT(models, i)
#define SCENE_NODE_COUNT (unk_801551EC.unk_17A4)   /* 0x80156990 */

#endif

/*
 * camera_native.h -- the animated-object records of the scene cameras (anim_object_start, camera_scene_dir_get, camera_scene_trigger_update):
 * a path-animated level object (AnimObj) with a control record (AnimCtl) behind +108, the scene it follows (AnimScene) and the 68-byte
 * keys of the scene's key array (AnimKey). The keys of one array are made at their addresses, 68 bytes apart (the way anim_path_reset does).
 */
#ifndef CAMERA_NATIVE_H
#define CAMERA_NATIVE_H
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_table.h"

#define ANIM_KEY_N64_SIZE 68u

/* The key `idx` of the scene's key array. The original reads the key count only in some paths, so the index is not tested against it
 * here (a recorded image holds the count only when the original read it); a key outside the memory view or over another object is a fault
 * of the table (nat_table.h). */
static inline AnimKey *anim_scene_key(const AnimScene *scene, s32 idx)
{
    return NAT_TABLE_RECORD(AnimKey, scene->keys, idx, ANIM_KEY_N64_SIZE);
}

/* The collision polygon number `idx` (24 bytes apiece from g_polys). */
static inline CollPoly *coll_poly_at(u32 idx)
{
    return NAT_TABLE_RECORD(CollPoly, g_polys, idx, 24u);
}
#endif

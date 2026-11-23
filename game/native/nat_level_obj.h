/*
 * nat_level_obj.h -- the LevelObject element of the level object pool that a pool record pointer names.
 *
 * The 130 records of the pool (level_objects, 112 bytes from 0x8014D280) are a LevelObject root array and, to the venue and camera code, Target and
 * AnimObj records made over the same bytes (nat_obj_at). A pointer to such a record maps to the address of the record, but a pointer typed LevelObject
 * must be the root element: an AnimObj or Target host has another layout, so a LevelObject member written through it lands in a member of the
 * other record (handle and state of the sound code landed in AnimObj.m[2] and m[3]). level_object_of turns any pointer to a pool record (root
 * element, Target, AnimObj or dormant LevelObject view) into the root element; level_object_at does the same for the record's N64 address.
 */
#ifndef NAT_LEVEL_OBJ_H
#define NAT_LEVEL_OBJ_H
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_idx.h"

#define LEVEL_OBJECT_POOL_N64 0x8014D280u
#define LEVEL_OBJECT_POOL_COUNT 130
#define LEVEL_OBJECT_POOL_STRIDE 112u

static inline LevelObject *level_object_at(u32 n64)
{
    if (n64 == 0)
        return NULL;
    return &level_objects[nat_idx((s32)((n64 - LEVEL_OBJECT_POOL_N64) / LEVEL_OBJECT_POOL_STRIDE), LEVEL_OBJECT_POOL_COUNT)];
}

static inline LevelObject *level_object_of(const void *record)
{
    return level_object_at(nat_map_n64(record));
}

/* The path-animated view (AnimObj) of a pool record (Target, LevelObject or AnimObj pointer): the pool bytes are one record seen as several types. */
static inline AnimObj *anim_object_of(const void *record)
{
    return (AnimObj *)nat_obj_at(NAT_SID_AnimObj, nat_map_n64(record));
}
#endif

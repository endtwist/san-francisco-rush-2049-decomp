/*
 * nat_level_obj.h -- the LevelObject element of the level object pool that a pool record pointer names.
 *
 * The 130 records of the pool (level_objects, 112 bytes from 0x8014D280) are one record type in the original; the venue code names them as
 * Target and the path-animation code as AnimObj. The three native structs have one layout (types.h: every N64 offset at the same native
 * offset), so a Target or AnimObj pointer to a pool record is the root element itself (native_ser.c: pool_record_sid). level_object_of
 * turns a pointer to a pool record of any of the three types into its LevelObject; level_object_at does the same for the record's N64 address.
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

/* the pool record as the path-animation code names it (the same native record) */
static inline AnimObj *anim_object_of(const void *record)
{
    return (AnimObj *)level_object_of(record);
}

/* The control record of a path-animated pool record (+0x6C): the venue code stores there the record of its kind (venue_object_node_activate:
 * a pool element, a static record), the path code reads it as an AnimCtl; the AnimCtl at that address (nat_obj_at: the view of the bytes). */
static inline AnimCtl *anim_ctl_of(const void *control)
{
    return control != NULL ? (AnimCtl *)nat_obj_at(NAT_SID_AnimCtl, nat_map_n64(control)) : NULL;
}
#endif

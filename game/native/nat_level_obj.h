/*
 * nat_level_obj.h -- the LevelObject element of the level object pool that a pool record pointer names.
 *
 * The 130 records of the pool (level_objects, 112 bytes each) are one record type in the original; the venue code names them as Target and the
 * path-animation code as AnimObj. The three native structs have one layout (types.h: every N64 offset at the same native offset), so a Target or
 * AnimObj pointer to a pool record is the root element itself (native_ser.c: pool_record_sid). level_object_of turns a pointer to a pool record of
 * any of the three types into its LevelObject (a pointer outside the pool is a fault).
 */
#ifndef NAT_LEVEL_OBJ_H
#define NAT_LEVEL_OBJ_H
#include "native/types.h"
#include "native/nat.h"
#include "../tools/native/harness/nat_ser.h"   /* nat_obj_at / nat_map_n64 until the heap views (lane multiview) replace them */
#include "native/nat_idx.h"
#include "native/nat_heap.h"

#define LEVEL_OBJECT_POOL_COUNT 130

static inline LevelObject *level_object_of(const void *record)
{
    if (record == NULL)
        return NULL;
    return &level_objects[nat_idx((s32)((const LevelObject *)record - level_objects), LEVEL_OBJECT_POOL_COUNT)];
}

/* the pool record as the path-animation code names it (the same native record) */
static inline AnimObj *anim_object_of(const void *record)
{
    return (AnimObj *)level_object_of(record);
}

/* The record a pool record names as its target (Target.link, the level's object list): the pool record itself, as the venue code names it. */
static inline Target *target_of(const void *record)
{
    return (Target *)level_object_of(record);
}

/* The control record of a path-animated pool record (+0x6C): the venue code stores there the record of its category (venue_object_node_activate:
 * a record of the category's pool), the path code reads the same bytes as an AnimCtl: the AnimCtl view of that heap place (nat_heap.h). A path
 * object's control record is always a pool record of the heap. */
static inline AnimCtl *anim_ctl_of(const void *control)
{
    return control != NULL ? (AnimCtl *)nat_heap_view(NAT_SID_AnimCtl, control, 0) : NULL;
}
#endif

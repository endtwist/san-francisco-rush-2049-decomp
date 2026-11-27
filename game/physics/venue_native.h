/*
 * venue_native.h -- the venue object records: the object (Target), placement scene (AnimScene) and model node (ModelNode) tables, and the category
 * state records of the pools.
 *
 * A venue object is a Target made at its address; the placement scenes are AnimScene records behind venue_scene_records, the model nodes ModelNode
 * records behind scene_boxes, the per-category state records heap pool memory whose element type the model does not name (only its size,
 * venue_stride[category]). The loaders and the heap hand these out at fixed strides: the element at index i is the record of the table at that index
 * (nat_table.h), as movcoll_native.h reaches the body table.
 */
#ifndef VENUE_NATIVE_H
#define VENUE_NATIVE_H
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_idx.h"
#include "native/nat_table.h"
#include "native/nat_level_obj.h"

#define VENUE_CATEGORIES 8
#define SCENE_N64_SIZE 36u
#define MODEL_NODE_N64_SIZE 104u

/* The level object at the place a pointer of the state names (a pool record of level_objects: the object is the Target that starts there); NULL for
 * NULL. */
static inline Target *venue_object_of(const void *p)
{
    return target_of(p);
}

/* The placement scene `index` of the venue: element of the array behind venue_scene_records. */
static inline AnimScene *venue_scene(s32 index)
{
    return NAT_TABLE_RECORD(AnimScene, venue_scene_records, index, SCENE_N64_SIZE);
}

/* The model node `index` of the venue: element of the array scene_boxes points at. */
static inline ModelNode *venue_model_node(s32 index)
{
    return NAT_TABLE_RECORD(ModelNode, scene_boxes, index, MODEL_NODE_N64_SIZE);
}

/* The model key of a placement scene: the word of its control record member (cur). The path code stores there the record it runs (a place in the
 * venue's heap block: the key is its original address); before that the word is the file's object id or -1 (an index of the union). */
u32 heap_payload_origin(const void *p);   /* native/nat_heap.h: the original's address of a byte of a heap payload */
static inline s32 venue_scene_key(const AnimScene *scene)
{
    if (scene->cur.owner == NULL)
        return 0;
    if (nat_index_union_is_index(scene->cur))
        return (s32)scene->cur.index;
    return (s32)heap_payload_origin(scene->cur.owner);
}

/* The object made for placement key `i` of the level (audio/venue_placements_spawn.c), NULL when none was. */
Target *placement_object(u32 i);
void placement_objects_set(Target **objects, s32 count);   /* the table of a recorded image (the harness, dc_placement.h): taken over, freed by the next */

/* The first object of the level's object list (the head of the used list of the level pool). */
static inline Target *venue_first_object(void)
{
    return venue_object_of(level_obj_pool.active);
}

/* The object after `node` in the level's object list. The link points at an element of the pool memory (a LevelObject of level_objects): the next
 * object is the Target that starts there, not the record the typed pointer names. */
static inline Target *venue_next_object(const Target *node)
{
    return venue_object_of(node->link);
}

/* The category state records. The pools (venue_pool_base / venue_pool_next, heap memory the venue load allocates) and the static tables
 * (venue_static_state) hold the records of a category venue_stride[category] bytes apart, as the original lays them out: record i of a pool sits at
 * the pool's base plus i times the stride. The model's record type of a category:
 *   2  the motion record of a hit cone / debris: two AngleVec, the angular velocity and the velocity 12 bytes on (venue_motion; the record is
 *      reached as its first AngleVec)
 *   4  AnimCtl (placement scene objects: the venue code sets its scene, the path code runs it; nat_level_obj.h anim_ctl_of)
 *   5  VenueSlot (battle pickup slots: venue_pickup_slot)
 *   6  TargetData (coins: coin_object_update, target_pickup_collect)
 * The other categories have no record type in the model (their records are only addressed, never read by native code): -1. */
static inline s32 venue_record_sid(s32 category)
{
    switch (nat_idx(category, VENUE_CATEGORIES)) {
    case 2: return NAT_SID_AngleVec;
    case 4: return NAT_SID_AnimCtl;
    case 5: return NAT_SID_VenueSlot;
    case 6: return NAT_SID_TargetData;
    default: return -1;
    }
}

/* physics/venue_records.c: the records of each category table as an array of typed records, a record's index its position there.
 *   venue_record(category, pooled, index)  record `index` of the category's pool (pooled 1: venue_pool_base) or static table (0: venue_static_state)
 *   venue_record_n64(record)               the record's original address: its table's base plus its index times venue_stride
 *   venue_pool_cursor_index(category)      the index of the pool cursor (venue_pool_next) in its pool
 *   venue_pool_cursor_advance(category)    moves the pool cursor one record on (an address: after the last record it names the bytes past the pool)
 *   venue_motion(record, part)             part 0 (the angular velocity) or 1 (the velocity) of a category 2 motion record */
void *venue_record(s32 category, s32 pooled, s32 index);
u32 venue_record_n64(const void *record);
s32 venue_pool_cursor_index(s32 category);
void venue_pool_cursor_advance(s32 category);
AngleVec *venue_motion(const void *record, s32 part);
const AngleVec *venue_spin(const void *record);   /* the spin record of a category 0 object (static or pooled) */

/* The pickup slot `index` of the pool of category 5 (16 slots, 136 bytes apart: the original's constant): a VenueSlot record. */
#define VENUE_SLOT_N64_SIZE 136u
static inline VenueSlot *venue_pickup_slot(s32 index)
{
    return NAT_TABLE_RECORD(VenueSlot, venue_pool_base.p[5], index, VENUE_SLOT_N64_SIZE);
}

#endif

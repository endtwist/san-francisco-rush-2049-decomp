/*
 * venue_native.h -- the venue object records: the object (Target), placement scene (AnimScene) and model node (ModelNode) tables, and the category
 * state records of the pools.
 *
 * A venue object is a Target made at its address; the placement scenes are AnimScene records behind venue_scene_records, the model nodes ModelNode
 * records behind scene_boxes, the per-category state records heap pool memory whose element type the model does not name (only its size,
 * venue_stride[category]). None of these arrays is a native array of records yet (the loaders hand out loader memory with fixed strides), so the
 * element at index i is reached through its address (nat_obj_at), as movcoll_native.h does for the body table.
 */
#ifndef VENUE_NATIVE_H
#define VENUE_NATIVE_H
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_idx.h"

#define VENUE_CATEGORIES 8
#define SCENE_N64_SIZE 36u
#define MODEL_NODE_N64_SIZE 104u

/* The level object at an address (NULL for 0) / the one a pool word points at. */
static inline Target *venue_object_at(u32 n64)
{
    return n64 != 0 ? (Target *)nat_obj_at(NAT_SID_Target, n64) : NULL;
}

/* The placement scene `index` of the venue: element of the array behind venue_scene_records. */
static inline AnimScene *venue_scene(s32 index)
{
    return (AnimScene *)nat_obj_at(NAT_SID_AnimScene, nat_map_n64(venue_scene_records) + (u32)index * SCENE_N64_SIZE);
}

/* The model node `index` of the venue: element of the array scene_boxes holds the address of. */
static inline ModelNode *venue_model_node(s32 index)
{
    return (ModelNode *)nat_obj_at(NAT_SID_ModelNode, scene_boxes + (u32)index * MODEL_NODE_N64_SIZE);
}

/* The model key of a placement scene (a path animated scene keeps its control record there). */
static inline s32 venue_scene_key(const AnimScene *scene)
{
    return (s32)nat_map_n64(scene->cur);
}

/* The object made for placement key `i` of the level (audio/venue_placements_spawn.c), NULL when none was. */
Target *placement_object(u32 i);
void placement_objects_import(s32 count);

/* The first object of the level's object list (the head of the used list of the level pool). */
static inline Target *venue_first_object(void)
{
    return venue_object_at(nat_map_n64(level_obj_pool.active));
}

/* The object after `node` in the level's object list. The link points at an element of the pool memory (a LevelObject of level_objects), so the next
 * object is made at its address instead of read through the typed pointer. */
static inline Target *venue_next_object(const Target *node)
{
    return venue_object_at(nat_map_n64(node->link));
}

/* The category state records. The pools (venue_pool_base / venue_pool_next, heap memory the venue load allocates) and the static tables
 * (venue_static_state) hold the records of a category venue_stride[category] bytes apart, as the original lays them out: record i of a pool sits at
 * the pool's base plus i times the stride. The model's record type of a category:
 *   2  the motion record of a hit cone / debris: two AngleVec, the angular velocity and the velocity 12 bytes on (venue_motion; the record is
 *      reached as its first AngleVec)
 *   4  VenueSceneRef (placement scene objects)
 *   5  VenueSlot (battle pickup slots: venue_pickup_slot)
 *   6  TargetData (coins: coin_object_update, target_pickup_collect)
 * The other categories have no record type in the model (their records are only addressed, never read by native code): -1. */
static inline s32 venue_record_sid(s32 category)
{
    switch (nat_idx(category, VENUE_CATEGORIES)) {
    case 2: return NAT_SID_AngleVec;
    case 4: return NAT_SID_VenueSceneRef;
    case 5: return NAT_SID_VenueSlot;
    case 6: return NAT_SID_TargetData;
    default: return -1;
    }
}

/* The original (N64) address of a category record: its pool's base plus its index times the stride, the address the record was made at. A
 * record of a typed category is a native object registered at that address; an untyped one is a view of the pool bytes. */
static inline u32 venue_record_n64(const void *record)
{
    u32 n64 = nat_obj_n64(record);

    return n64 != 0 ? n64 : nat_map_n64(record);
}

/* The original address `n` category records after `p` in the pool or table of `category` (venue_stride[category] bytes apart). A pool cursor
 * moves by addresses (venue_pool_next): after the last record it names the bytes past the pool, which hold no record. */
static inline u32 venue_record_n64_after(const void *p, s32 category, s32 n)
{
    return venue_record_n64(p) + (u32)(venue_stride[nat_idx(category, VENUE_CATEGORIES)] * n);
}

/* The record of struct `sid` at original address `n64` (the same native object for every call) / the view of the bytes at `n64` (no record). */
static inline void *venue_object(s32 sid, u32 n64) { return nat_obj_at(sid, n64); }
static inline void *venue_view(u32 n64) { return nat_map_host(n64); }

/* `n` category records after `p`, as the typed record of the category, or for an untyped category the view of its bytes. */
static inline void *venue_record_after(const void *p, s32 category, s32 n)
{
    const u32 n64 = venue_record_n64_after(p, category, n);
    const s32 sid = venue_record_sid(category);

    return sid >= 0 ? venue_object(sid, n64) : venue_view(n64);
}

/* The pool cursor `n` category records after `p`: the bytes there as an address, no record (after the last record they are the next heap block's). */
static inline void *venue_cursor_after(const void *p, s32 category, s32 n)
{
    return venue_view(venue_record_n64_after(p, category, n));
}

/* Part `part` of the motion record of a category 2 object (`record`, the object's data word): 0 the angular velocity, 1 the velocity. */
static inline AngleVec *venue_motion(const void *record, s32 part)
{
    return (AngleVec *)venue_object(NAT_SID_AngleVec, venue_record_n64(record) + 12u * (u32)nat_idx(part, 2));
}

/* The pickup slot `index` of the pool of category 5 (16 slots, 136 bytes apart: the original's constant): a VenueSlot record. */
#define VENUE_SLOT_N64_SIZE 136u
static inline VenueSlot *venue_pickup_slot(s32 index)
{
    return (VenueSlot *)venue_object(NAT_SID_VenueSlot, venue_record_n64(venue_pool_base.p[5]) + (u32)index * VENUE_SLOT_N64_SIZE);
}

#endif

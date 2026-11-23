/*
 * venue_native.h -- the venue object records as the native conversion of venue_object_node_activate, venue_object_spawn_node, venue_placements_spawn and
 * model_node_tree_create see them.
 *
 * A venue object is a Target (the 112-byte level object record) made at its address; the placement scenes are AnimScene records (36 bytes) behind
 * venue_scene_records, the model nodes ModelNode records (104 bytes) behind scene_boxes, the per-category state records heap pool memory whose element
 * type the model does not name (only its size, venue_stride[category]). None of these arrays is a native array of records yet (the loaders hand out
 * loader memory with N64 strides), so the element at index i is made at its N64 address with nat_obj_at, as movcoll_native.h does for the body table.
 */
#ifndef VENUE_NATIVE_H
#define VENUE_NATIVE_H
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_idx.h"

#define VENUE_CATEGORIES 8
#define SCENE_N64_SIZE 36u
#define MODEL_NODE_N64_SIZE 104u

/* The level object at an N64 address (NULL for 0) / the one a pool word points at. */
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

/* The model key of a placement scene (the word at +32; a path animated scene keeps its control record there). */
static inline s32 venue_scene_key(const AnimScene *scene)
{
    return (s32)nat_map_n64(scene->cur);
}

/* The object made for placement key `i` of the level (audio/venue_placements_spawn.c), NULL when none was; and, under the harness, the table made from the key
 * words of a recorded image. */
Target *placement_object(u32 i);
void placement_objects_import(void);

/* The pickup slot `index` of the pool of category 5 (16 slots of 136 bytes): made at its N64 address. */
#define VENUE_SLOT_N64_SIZE 136u
static inline VenueSlot *venue_pickup_slot(s32 index)
{
    return (VenueSlot *)nat_obj_at(NAT_SID_VenueSlot, nat_map_n64(venue_pool_base.p[5]) + (u32)index * VENUE_SLOT_N64_SIZE);
}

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

/* `n` category records after `p` in the pool or table of `category`: the records are venue_stride[category] bytes (N64) apart. */
static inline void *venue_record_after(const void *p, s32 category, s32 n)
{
    return nat_map_host(nat_map_n64(p) + (u32)(venue_stride[nat_idx(category, VENUE_CATEGORIES)] * n));
}

#endif

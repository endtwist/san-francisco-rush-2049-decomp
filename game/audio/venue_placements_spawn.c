/*
 * venue_placements_spawn — instantiates the placed objects of the current venue.
 *
 * Returns at once if gstate has the attract bit (8) set while expansion_pak is 0. Otherwise it walks the placement records
 * (venue_scene_records, venue_scene_count of them). A record with an action tag above 0 is skipped in game mode 2 unless one of its
 * resources has the force flag, and its moving-collision tag is disabled with movcoll_disable_tag. Records chosen by the low and high detail flags
 * (against hhigh) spawn each resource that has the spawn flag as an object node with venue_object_spawn_node; with level_objects_no_hud set,
 * movcoll_restore_tag(action) is called for the tag too. Records with the only-tag flag just disable their tag.
 *
 * With level_objects_no_hud clear it also allocates the per-category object arrays (VENUE_CATEGORIES categories, counts venue_pool_count) and the
 * moving-body table from the heap, and resolves the placement keys to nodes. In game mode 6 it clears the pickup slots. At the end it resets
 * movcoll_body_count, copies the category array bases to venue_pool_next and runs venue_object_node_activate on every node of the pool; mode 6
 * then calls battle_pickup_setup.
 *
 * ROM: 0x800B2DF8 (1428 bytes)  venue_placements_spawn
 *
 * The placement records are AnimScene records and their resources AnimKey records (camera/camera_native.h and venue_native.h), the pools are
 * venue_pool_base / venue_pool_next / venue_pool_count, the moving-body table is movcoll_bodies, the level objects are Target records. The
 * placement keys (level.placement_keys) are loader words, read only; the object made for each key is an entry of the table behind
 * placement_object (the original overwrote the key word with the object's address, or 0).
 *
 */
#include "native/types.h"
void movcoll_disable_tag(u32 id);
#include "native/nat_stage.h"
#include <stdlib.h>
#include "camera/camera_native.h"
#include "physics/venue_native.h"
void pp_movcoll_restore_tag(s32 arg0);

s32 pp_venue_object_spawn_node(AnimScene *scene, ModelNode *model, s16 parent, const f32 *pos, s8 index, s32 place, s32 other);
void pp_venue_object_node_activate(Target *node);
u32 pp_heap_alloc(Heap *heap, u32 size);   /* memory/heap_alloc.c */
void battle_pickup_setup(s32 keep_array);   /* battle/src/battle_main.c */

#define GSTATE_ATTRACT 8u               /* the attract-mode bit of gstate */
#define MODE_RACE_CHECK 2               /* game mode 2: placements with an action tag spawn only when a resource asks for it */
#define MODE_BATTLE 6
#define SCENE_USE_LOW 4                 /* placement scene flags: shown in the low / high detail level, only one of them, only the other */
#define SCENE_USE_HIGH 8
#define SCENE_NOT_ENABLED 32768
#define SCENE_OTHER 16
#define SCENE_ONLY_TAG 2048
#define RES_SPAWN 1                     /* resource (AnimKey) flags */
#define RES_REPLACED 4096
#define RES_FORCE 16777216
#define SLOT_COUNT 16
#define BODY_N64_SIZE 64

/* The objects made for the placement keys: element i is the object whose model key is the key word i of the level's key array (level.placement_keys,
 * loader data), or NULL. The original overwrote the key word with the object's address (or 0); the key array is read only here and the
 * object is kept as a pointer in this table (race_car_object_hit_test reads it through placement_object). */
static Target **placement_objects;
static s32 placement_object_count;

/* The object of placement key i, NULL when no object was made for it; an index outside the key array is a fault (the original read past it). */
Target *placement_object(u32 i)
{
    if (i >= (u32)placement_object_count) {
        pp_fault("placement_object: key index outside the key array", i);
        return NULL;
    }
    return placement_objects[i];
}

/* The harness image holds the key words after the original's pass (an address or 0): the table made from the first `count` of them (the image does not
 * carry the key count, the original read the key words by index without a bound). */
void placement_objects_import(s32 count)
{
    s32 i;

    free(placement_objects);
    placement_object_count = count;
    placement_objects = (Target **)calloc((size_t)(placement_object_count > 0 ? placement_object_count : 1), sizeof(Target *));
    for (i = 0; i < placement_object_count; i++) {
        u32 key = nat_peek_u32(nat_map_n64(level.placement_keys) + (u32)i * 4u);

        /* a key the original did not overwrite is no address: no object was made for it */
        placement_objects[i] = (key & ~(GC_RDRAM_SIZE - 1u)) == GC_KSEG0(0) ? venue_object_at(key) : NULL;   /* an address word */
    }
}

/* the key word i of the level's key array (loader data) */
static u32 key_word(s32 i)
{
    return nat_peek_u32(nat_map_n64(level.placement_keys) + (u32)i * 4u);
}

/* Does the placement have a resource that is forced into the race? */
static s32 scene_forced(const AnimScene *scene)
{
    s32 j;

    for (j = 0; j < scene->count; j++) {
        if (anim_scene_key(scene, j)->key_flags & RES_FORCE)
            return 1;
    }
    return 0;
}

/* Spawns the objects of the placements that apply to this detail level and tags the moving collision of the others. */
static void placements_spawn(void)
{
    f32 origin[3] = { 0.0f, 0.0f, 0.0f };
    s32 i;

    for (i = 0; i < venue_scene_count.count; i++) {
        AnimScene *scene = venue_scene(i);
        u32 flags;
        s32 j;

        if (game_mode == MODE_RACE_CHECK && scene->id > 0 && !scene_forced(scene)) {
            movcoll_disable_tag(scene->id);
            continue;
        }
        flags = (u32)scene->flags;
        if (((flags & SCENE_USE_LOW) && (flags & SCENE_USE_HIGH)) || (hhigh && (flags & SCENE_USE_HIGH)) || (!hhigh && (flags & SCENE_USE_LOW))) {
            s32 enabled = (flags & SCENE_NOT_ENABLED) ? 0 : 1;
            s32 other = (flags & SCENE_OTHER) ? 0 : 1;

            for (j = 0; j < scene->count; j++) {
                AnimKey *resource = anim_scene_key(scene, j);

                if (level_objects_no_hud)
                    resource->key_flags = (s32)((u32)resource->key_flags & ~(u32)RES_REPLACED);
                if (resource->key_flags & RES_SPAWN)
                    pp_venue_object_spawn_node(scene, NULL, -1, origin, (s8)i, enabled, other);
            }
            if (level_objects_no_hud && scene->id > 0)
                pp_movcoll_restore_tag((s32)scene->id);
        } else if (flags & SCENE_ONLY_TAG) {
            movcoll_disable_tag(scene->id);
        }
    }
}

/* The per-category pools, the moving-body table, and the placement keys resolved to the objects made for them. */
static void pools_allocate(void)
{
    s32 i;

    for (i = 0; i < VENUE_CATEGORIES; i++) {
        if (venue_pool_count[i])
            venue_pool_base.p[i] = nat_map_host((u32)pp_heap_alloc(NULL, (u32)(venue_stride[i] * venue_pool_count[i])));
    }
    if (movcoll_body_slots)
        movcoll_bodies = (MovcollBody *)nat_obj_at(NAT_SID_MovcollBody, (u32)pp_heap_alloc(NULL, (u32)(movcoll_body_slots * BODY_N64_SIZE)));
    free(placement_objects);
    placement_object_count = placement_key_count;
    placement_objects = (Target **)calloc((size_t)(placement_object_count > 0 ? placement_object_count : 1), sizeof(Target *));
    for (i = 0; i < placement_object_count; i++) {
        u32 key = key_word(i);
        Target *node;

        for (node = venue_first_object(); node != NULL; node = venue_next_object(node)) {
            if ((node->flags & 8) && (u32)node->key == key) {
                placement_objects[i] = node;
                break;
            }
        }
        if (NAT_HARNESS())   /* the recorded image holds the address of the object, or 0, in the key word */
            nat_poke_u32(nat_map_n64(level.placement_keys) + (u32)i * 4u, placement_objects[i] != NULL ? nat_map_n64(placement_objects[i]) : 0u);
    }
}

void pp_venue_placements_spawn(void)
{
    Target *node;
    s32 i;

    if ((gstate & GSTATE_ATTRACT) && !expansion_pak)
        return;
    if (venue_scene_count.count)
        placements_spawn();
    if (!level_objects_no_hud)
        pools_allocate();
    if (game_mode == MODE_BATTLE) {
        for (i = 0; i < SLOT_COUNT; i++) {
            VenueSlot *slot = venue_pickup_slot(i);

            slot->active = 0;
            slot->object[0] = -1;
            slot->object[1] = -1;
            slot->object[2] = -1;
        }
    }
    movcoll_body_count = 0;
    for (i = 0; i < VENUE_CATEGORIES; i++) {
        if (venue_pool_count[i])
            venue_pool_next.p[i] = venue_pool_base.p[i];
    }
    for (node = venue_first_object(); node != NULL; node = venue_next_object(node))
        pp_venue_object_node_activate(node);
    if (game_mode == MODE_BATTLE)
        battle_pickup_setup((s32)level_objects_no_hud);
}

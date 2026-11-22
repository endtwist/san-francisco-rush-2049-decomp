/*
 * venue_placements_spawn — instantiates the placed objects of the current venue.
 * (The name is a leftover; it does not touch sound.)
 *
 * Returns at once if bit 8 of debug_flags (0x801174B4) is set while 0x80156994
 * is 0. Otherwise it walks the placement records at *0x801392D0 (36 bytes each,
 * count at 0x801392D4). A record with an action tag above 0 is skipped in game
 * mode 2 (0x8014A110) unless one of its resources has flag 0x1000000, and its
 * moving-collision tag is disabled with movcoll_disable_tag. Records chosen by
 * flag bits 4 and 8 (against the byte 0x80152570) spawn each resource that has
 * flag bit 1 as an object node with venue_object_spawn_node; with the byte
 * 0x80150DD0 set, pp_movcoll_restore_tag(action) is called for the tag too.
 * Records with flag 2048 only disable their tag.
 *
 * With 0x80150DD0 clear it also allocates the per-category object arrays
 * (eight categories, counts at 0x80150E28) and the 64-byte moving-body table
 * from the heap, and resolves the keys at 0x801497C0 to nodes. In game mode 6
 * it clears the sixteen 136-byte slots of category 5. At the end it resets the
 * counter 0x80150F80, copies the category array bases to 0x80150E98 and runs
 * venue_object_node_activate on every node of the pool at 0x80143FC8; mode 6 then
 * calls func_8039133C.
 *
 * (venue_object_spawn_node and venue_object_node_activate, which the original held as private
 * copies here, are physics/venue_object_spawn_node.c and physics/venue_object_node_activate.c.)
 *
 * ROM: 0x800B2DF8 (1428 bytes)  venue_placements_spawn
 *
 * Native: the placement records are AnimScene records and their resources AnimKey records (made at their N64 addresses, camera/camera_native.h and
 * venue_native.h), the pools venue_pool_base / venue_pool_next / venue_pool_count, the moving-body table movcoll_bodies, the level objects Target records.
 * The placement keys (level.placement_keys) are words that start as model keys and are overwritten with the object made for the key (or 0), read and
 * written as words. The spawn and the activation are called directly, as the original ran its own copies. The overlay call at game mode 6 stays a
 * registry call until the overlay is a function of its own.
 *
 * dc-direct: 0x800ABCC8=physics/venue_object_spawn_node.c, 0x800AB7D8=physics/venue_object_node_activate.c
 */
#include "pp_rt.h"
#include "rom_calls.h"
#undef movcoll_disable_tag   /* the converted function, called directly */
void movcoll_disable_tag(u32 id);
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_idx.h"
#include "native/nat_bounds.h"
#include "camera/camera_native.h"
#include "physics/movcoll_native.h"
#include "physics/venue_native.h"
void pp_movcoll_restore_tag(s32 arg0);

s32 pp_venue_object_spawn_node(AnimScene *scene, ModelNode *model, s16 parent, const f32 *pos, s8 index, s32 place, s32 other);
void pp_venue_object_node_activate(Target *node);
void pp_venue_placements_spawn(void);
u32 pp_heap_alloc(Heap *heap, u32 size);   /* memory/heap_alloc.c */
void b_8039133C_pickup_setup(s32 keep_array);   /* battle/src/battle_main.c */

#define GSTATE_ATTRACT 8u               /* game state bit 3 */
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

/* the word of the placement key array at index i (a key, or the N64 address of the object made for it) */
static u32 key_word(s32 i)
{
    return nat_peek_u32(nat_map_n64(level.placement_keys) + (u32)i * 4u);
}

static void key_word_set(s32 i, u32 value)
{
    nat_poke_u32(nat_map_n64(level.placement_keys) + (u32)i * 4u, value);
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

    for (i = 0; i < unk_801392D4.unk_0; i++) {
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
    for (i = 0; i < unk_801497EC; i++) {
        u32 key = key_word(i);
        Target *node;

        for (node = venue_first_object(); node != NULL; node = venue_next_object(node)) {
            if ((node->flags & 8) && (u32)node->key == key) {
                key_word_set(i, nat_map_n64(node));
                break;
            }
        }
        if (key == key_word(i))
            key_word_set(i, 0);
    }
}

/* venue_placements_spawn @ 0x800B2DF8 */
void pp_venue_placements_spawn(void)
{
    Target *node;
    s32 i;

    if ((gstate & GSTATE_ATTRACT) && !unk_80156994)
        return;
    if (unk_801392D4.unk_0)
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
        b_8039133C_pickup_setup((s32)level_objects_no_hud);   /* the battle pickup table set-up (battle/src/battle_main.c) */
}

PPRet pp_thunk_venue_placements_spawn(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_venue_placements_spawn();
    return r;
}
const PPPortInfo pp_info_venue_placements_spawn = { "venue_placements_spawn", 0x800B2DF8u, "", 'v', 32, pp_thunk_venue_placements_spawn, 'g' };

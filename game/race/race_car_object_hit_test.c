/*
 * race_car_object_hit_test — tests one car against the world objects it can touch and runs their hit handlers.
 *
 * Despite its name it sets nothing up; it is the per-car object hit test. The argument is the player slot. It returns at once in attract mode (game
 * state bit 8) unless the debug flag is set. In battle mode (game_mode 6) it first walks the active object pool (obj_pool): each object whose type's
 * shape test (the function table indexed by ObjectModel.kind) accepts the car gets flag bit 4 and the player recorded, its onHit is called, and it is
 * removed from the pool. Then it finds the leaf of the track's spatial tree (28-byte nodes behind level.object_tree, bounds in x and z) that holds
 * the car's position, and returns if the car is outside the tree. For every object in that leaf's list (object entries behind the leaf's first index)
 * with flag bits 2 and 8 set it runs the shape test for the object's shape (0..5; shapes 0 to 2 and 3 to 5 take their arguments in a different order)
 * and, on a hit, sets flag bit 4, records the player and calls onHit.
 *
 * ROM: 0x800BEAA0 (908 bytes)
 * Native: the car is game_car[player], the pool is obj_pool (typed active list of ObjNode, each holding its level object as a Target record), the
 * object types are object_models[] (shape = kind, onHit = callback), the objects of a leaf are Target records. The tree nodes are a loader-owned
 * table of ObjTreeNode records behind level.object_tree (tree_node: record by index, nat_table.h); the objects of a leaf are the entries of
 * placement_object (venue_placements_spawn.c), a table of Target pointers. The battle handlers take the pool record as its LevelObject element
 * (level_object_of). An object type past object_models names what the original's address names (NAT_AT); a shape past the shape test table in
 * the battle pool walk (the original calls the word there) is a fault.
 *
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat_pool.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "native/nat_stage.h"
#include "race/object_hit.h"
#include "native/nat_level_obj.h"
#include "physics/venue_native.h"
#include "native/nat_table.h"

void pp_race_car_object_hit_test(s16 player);

#define TREE_NODE_SIZE 28u

/* One node of the object tree (28 bytes in the loaded data: flags, the x and z bounds, count, first, child2 and child3): record `idx` of the
 * tree's node table (nat_table.h), as a copy. */
static ObjTreeNode tree_node(const ObjTreeNode *tree, u32 idx)
{
    return *NAT_TABLE_RECORD(ObjTreeNode, tree, idx, TREE_NODE_SIZE);
}

/* pp_pool_node_remove (memory/pool_node_remove.c) takes the pool as its PoolHdr (native/nat_pool.h): obj_pool has that member order (doubly, count,
 * size, node memory, active, free), an ObjNode's first two members are the two links of a PoolNode */
void pp_pool_node_remove(PoolHdr *pool, PoolNode *node);
_Static_assert(offsetof(ObjPool, active) == offsetof(PoolHdr, active) && offsetof(ObjPool, free) == offsetof(PoolHdr, free) &&
               offsetof(ObjPool, doubly) == offsetof(PoolHdr, doubly), "obj_pool is passed as a PoolHdr");

/* the typed shape tests, the positions of the shape test table (ObjectModel.kind) */
s32 pp_car_proximity_test(const s16 *player_index, const f32 *point, const f32 *radius_in, f32 *radial_error);
s32 pp_OverlapTarget(const s16 *slotp, const f32 *pos, const f32 *radiusp, f32 *dist);
s32 pp_target_overlap_low(const s16 *slotp, const f32 *pos, const f32 *radiusp, f32 *dist);
s32 pp_target_overlap_none(s32 first, s32 second, s32 third, s32 flag);
s32 pp_object_box_car_collide(const Target *object, const s16 *index, const void *arg2, const void *arg3);
s32 camera_scene_trigger_update(AnimObj *cam, s16 player, s32 arg2, s32 arg3);

/* the typed hit handlers of ObjectModel.callback */
void anim_object_start(AnimObj *cam);
void pp_target_pickup_collect(Target *t);
void pp_target_visual_start(Target *t);
void pp_target_knockdown_start(Target *t);
void mines_object_hit(Target *object);
void pp_target_hit_stationary_start(Target *t);
void pp_target_hit_turn_start(Target *t);
void battle_pickup_handler(LevelObject *obj);   /* battle/src/battle_main.c (a battle pickup: the entry of the level object pool) */
void battle_mine_trigger(LevelObject *obj);     /* battle/src/battle_main.c */


/* The shape test `shape` on an object and the player slot, in the form of shapes 0 to 2 (player, position, size): the only one the battle pool walk uses
 * (it calls the table entry of any shape, with no bound). */
static s32 shape_test_pos(s32 shape, Target *obj, s16 player)
{
    s16 slot = player;

    switch (shape) {
    case 0: return pp_car_proximity_test(&slot, &obj->pos[0], &obj->radius, NULL);
    case 1: return pp_OverlapTarget(&slot, &obj->pos[0], &obj->radius, NULL);
    case 2: return pp_target_overlap_low(&slot, &obj->pos[0], &obj->radius, NULL);
    case 3: return pp_target_overlap_none(0, 0, 0, 0);
    case 4:
    case 5: pp_fault("race_car_object_hit_test: a shape test that takes the object first, called with the position form", (u32)shape); return 0;
    default: pp_fault("race_car_object_hit_test: a shape past the shape test table (the original calls the word there)", (u32)shape); return 0;
    }
}

/* The form of shapes 3 to 5: the object and the player slot. The tree walk calls a shape's test for 0..5 only (the original's switch skips any
 * other shape). */
static s32 shape_test_obj(s32 shape, Target *obj, s16 player)
{
    s16 slot = player;

    switch (shape) {
    case 3: return pp_target_overlap_none(0, 0, 0, 0);
    case 4: return pp_object_box_car_collide(obj, &slot, NULL, NULL);
    case 5: return camera_scene_trigger_update(anim_object_of(obj), slot, 0, 0);
    default: pp_fault("race_car_object_hit_test: a shape test that takes the position form, called with the object first", (u32)shape); return 0;   /* the tree walk passes 3..5 only */
    }
}

/* The nine hit handlers of the venue objects in the ObjectHitFn form (ObjectModel.callback): each takes the object the type's record is the type
 * of and calls its handler with the record it works on. */
void object_hit_anim_object_start(void *object) { anim_object_start(anim_object_of((Target *)object)); }
void object_hit_target_pickup_collect(void *object) { pp_target_pickup_collect((Target *)object); }
void object_hit_target_visual_start(void *object) { pp_target_visual_start((Target *)object); }
void object_hit_target_knockdown_start(void *object) { pp_target_knockdown_start((Target *)object); }
void object_hit_mines_object_hit(void *object) { mines_object_hit((Target *)object); }
void object_hit_target_hit_stationary_start(void *object) { pp_target_hit_stationary_start((Target *)object); }
void object_hit_target_hit_turn_start(void *object) { pp_target_hit_turn_start((Target *)object); }
void object_hit_battle_pickup_handler(void *object) { battle_pickup_handler(level_object_of((Target *)object)); }
void object_hit_battle_mine_trigger(void *object) { battle_mine_trigger(level_object_of((Target *)object)); }

/* ObjectModel.callback: the type's hit handler, called on the object */
void object_hit_handler(ObjectHitFn callback, Target *obj)
{
    callback(obj);
}

/* A hit: flag bit 4, the player that hit it, and the type's onHit handler. */
static void hit_record(Target *obj, const ObjectModel *type, s16 player)
{
    obj->flags = (u8)(obj->flags | 4);
    obj->slot = (s8)player;
    if (type->callback != NULL)
        object_hit_handler(type->callback, obj);
}

void pp_race_car_object_hit_test(s16 player)
{
    const CarData *car;
    ObjNode *node;
    ObjNode *next;
    const ObjTreeNode *tree_base;
    ObjTreeNode tree;
    f32 pos[3];
    u32 idx;
    u32 i;

    if ((gstate & 8) && expansion_pak == 0)
        return;
    if (game_mode == 6) {
        for (node = obj_pool.active; node != NULL; node = next) {
            Target *obj = node->obj;
            const ObjectModel *type = &NAT_AT(object_models, obj->type);

            next = node->link;
            if (shape_test_pos(type->kind, obj, player)) {
                hit_record(obj, type, player);
                pp_pool_node_remove((PoolHdr *)&obj_pool, (PoolNode *)node);
            }
        }
    }
    car = &NAT_AT(game_car, player);
    pos[0] = car->pos[0];
    pos[1] = car->pos[1];
    pos[2] = car->pos[2];
    tree_base = level.object_tree;
    idx = 0;
    for (;;) {
        tree = tree_node(tree_base, idx);
        if (!(tree.minx <= pos[0] && pos[0] < tree.maxx && tree.minz <= pos[2] && pos[2] < tree.maxz)) {
            return;
        }
        if (!(tree.flags & 1))
            break;
        {
            ObjTreeNode child = tree_node(tree_base, tree.child2);
            f32 z = child.maxz;
            f32 x = child.maxx;

            if (z <= pos[2])
                idx = pos[0] < x ? tree.count : tree.first;
            else
                idx = pos[0] < x ? tree.child2 : tree.child3;
        }
    }
    for (i = 0; i < tree.count; i++) {
        Target *obj = placement_object((u32)tree.first + i);

        if (obj != NULL && (obj->flags & 2) && (obj->flags & 8)) {
            const ObjectModel *type = &NAT_AT(object_models, obj->type);
            s32 shape = type->kind;

            if (shape < 0 || shape > 5)
                continue;
            if (shape <= 2 ? shape_test_pos(shape, obj, player) : shape_test_obj(shape, obj, player))
                hit_record(obj, type, player);
        }
    }
}

/*
 * race_car_object_hit_test — tests one car against the world objects it can touch and runs their hit handlers.
 *
 * Despite its name it sets nothing up; it is the per-car object hit test. The argument
 * is the player slot. It returns at once in attract mode (game state bit 8) unless the
 * byte at 0x80156994 is set. In battle mode (game_mode 6) it first walks the active
 * object pool at 0x80151AA8: each object whose type's shape test (function table at
 * 0x80117518) accepts the car gets flag bit 4 and the player recorded, its onHit is
 * called, and it is removed from the pool. Then it finds the leaf of the track's
 * spatial tree (28-byte nodes at the pointer 0x80149770, bounds in x and z) that holds
 * the car's position, and returns if the car is outside the tree. For every object in
 * that leaf's list (indices at the pointer 0x801497C0) with flag bits 2 and 8 set it
 * runs the shape test for the object's shape (0..5; shapes 0 to 2 and 3 to 5 take
 * their arguments in a different order) and, on a hit, sets flag bit 4, records
 * the player and calls onHit.
 *
 * ROM: 0x800BEAA0 (908 bytes)
 * Native: the car is game_car[player], the pool is obj_pool (typed active list of ObjNode, each holding its level object as a Target record),
 * the object types are object_models[] (shape = kind, onHit = callback), the objects of a leaf are Target records. The tree nodes and the key
 * array are loader-owned arrays that the model keeps as scattered words, so the leaf search reads them through a typed view of one node
 * (tree_node, an explicit big-endian gather) and the keys through nat_obj_at; a loader that hands the arrays out typed replaces both at the
 * switch. The shape tests are the typed functions in the positions of the table at 0x80117518 (the table is ROM data) and the hit handlers
 * those of the static set of nat_dispatch.h, found by the ROM address word of ObjectModel.callback. An object type or shape index outside its
 * table is a fault (the original read whatever lay beyond).
 *
 * dc-direct: 0x8010C6C8=game/physics/car_proximity_test.c, 0x8010C448=game/objects/OverlapTarget.c, 0x8010C588=game/objects/target_overlap_low.c, 0x8010C7CC=game/objects/target_overlap_none.c, 0x8010C02C=game/objects/object_box_car_collide.c, 0x8010C2E4=game/camera/camera_scene_trigger_update.c, 0x800C1604=game/camera/anim_object_start.c, 0x8010DF90=game/objects/target_pickup_collect.c, 0x8010E72C=game/objects/target_visual_start.c, 0x8010D9CC=game/objects/target_knockdown_start.c, 0x8010DCFC=frontend/fe10_ptpak.c, 0x8010DAF8=game/objects/target_hit_stationary_start.c, 0x8010DBB8=game/objects/target_hit_turn_start.c, 0x8010D3C0=battle/battle_adapters.c, 0x8010C7F4=battle/battle_adapters.c, 0x800AFA84=game/memory/pool_node_remove.c
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_idx.h"
#include "native/nat_bounds.h"
#include "native/nat_stage.h"
#include "native/nat_buf.h"
#include "native/nat_thunk_b6.h"
#include "native/nat_dispatch.h"
#include "race/object_hit.h"

void pp_race_car_object_hit_test(s16 player);

#define TREE_NODE_SIZE 28u
#define SHAPE_COUNT 6

/* One node of the object tree (28 bytes in the loaded data: flags +3, bounds +4 .. +16, count +20, first +22, child2 +24, child3 +26), read
 * through the address the tree pointer holds. */
static ObjTreeNode tree_node(u32 base, u32 idx)
{
    u32 a = base + idx * TREE_NODE_SIZE;
    ObjTreeNode n;

    n.flags = nt_get_u8(a + 3);
    n.minx = nt_get_f32(a + 4);
    n.maxx = nt_get_f32(a + 8);
    n.minz = nt_get_f32(a + 12);
    n.maxz = nt_get_f32(a + 16);
    n.count = nt_get_u16(a + 20);
    n.first = nt_get_u16(a + 22);
    n.child2 = nt_get_u16(a + 24);
    n.child3 = nt_get_u16(a + 26);
    return n;
}

/* The level object that the key array entry `i` (at the address the key pointer holds) names, or NULL. */
static Target *object_key(u32 keys, u32 i)
{
    u32 key = nt_word(keys + i * 4u);

    return key != 0 ? (Target *)nat_obj_at(NAT_SID_Target, key) : NULL;
}

/* the pool header and nodes as pp_pool_node_remove (memory/pool_node_remove.c) takes them */
typedef struct PoolNode PoolNode;
struct PoolNode { PoolNode *prev; PoolNode *next; };
typedef struct Pool { u8 doubly; PoolNode *active; PoolNode *free; } Pool;
void pp_pool_node_remove(Pool *pool, PoolNode *node);

/* the typed shape tests, the positions of the table at 0x80117518 (ObjectModel.kind) */
s32 pp_car_proximity_test(const s16 *player_index, const f32 *point, const f32 *radius_in, f32 *radial_error);
s32 pp_OverlapTarget(const s16 *slotp, const f32 *pos, const f32 *radiusp, f32 *dist);
s32 pp_target_overlap_low(const s16 *slotp, const f32 *pos, const f32 *radiusp, f32 *dist);
s32 pp_target_overlap_none(s32 arg0, s32 arg1, s32 arg2, s32 arg3);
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

NAT_DISPATCH_ROM_TABLE(hit_handler_roms, NAT_OBJECT_HIT_TARGETS)

/* The shape test `shape` on an object and the player slot, in the form of shapes 0 to 2 (player, position, size): the only one the battle pool walk uses. */
static s32 shape_test_pos(s32 shape, Target *obj, s16 player)
{
    s16 slot = player;

    switch (nat_idx(shape, SHAPE_COUNT)) {
    case 0: return pp_car_proximity_test(&slot, &obj->pos[0], &obj->radius, NULL);
    case 1: return pp_OverlapTarget(&slot, &obj->pos[0], &obj->radius, NULL);
    case 2: return pp_target_overlap_low(&slot, &obj->pos[0], &obj->radius, NULL);
    case 3: return pp_target_overlap_none(0, 0, 0, 0);
    default: pp_fault("race_car_object_hit_test: a shape test that takes the object first, called with the position form", (u32)shape); return 0;
    }
}

/* The form of shapes 3 to 5: the object and the player slot. */
static s32 shape_test_obj(s32 shape, Target *obj, s16 player)
{
    s16 slot = player;

    switch (nat_idx(shape, SHAPE_COUNT)) {
    case 3: return pp_target_overlap_none(0, 0, 0, 0);
    case 4: return pp_object_box_car_collide(obj, &slot, NULL, NULL);
    case 5: return camera_scene_trigger_update((AnimObj *)nat_obj_at(NAT_SID_AnimObj, nat_map_n64(obj)), slot, 0, 0);
    default: pp_fault("race_car_object_hit_test: a shape test that takes the position form, called with the object first", (u32)shape); return 0;
    }
}

/* ObjectModel.callback: the word is the ROM address of one of the nine handlers of the static set (nat_dispatch.h) */
void object_hit_handler(u32 callback, Target *obj)
{
    switch (nat_dispatch_id(hit_handler_roms, NAT_OH_COUNT_, callback)) {
    case NAT_OH_ANIM_OBJECT_START: anim_object_start((AnimObj *)nat_obj_at(NAT_SID_AnimObj, nat_map_n64(obj))); break;
    case NAT_OH_TARGET_PICKUP_COLLECT: pp_target_pickup_collect(obj); break;
    case NAT_OH_TARGET_VISUAL_START: pp_target_visual_start(obj); break;
    case NAT_OH_TARGET_KNOCKDOWN_START: pp_target_knockdown_start(obj); break;
    case NAT_OH_MINES_OBJECT_HIT: mines_object_hit(obj); break;
    case NAT_OH_TARGET_HIT_STATIONARY_START: pp_target_hit_stationary_start(obj); break;
    case NAT_OH_TARGET_HIT_TURN_START: pp_target_hit_turn_start(obj); break;
    case NAT_OH_ROM_8010D3C0: battle_pickup_handler((LevelObject *)nat_ptr(nat_map_n64(obj))); break;
    case NAT_OH_ROM_8010C7F4: battle_mine_trigger((LevelObject *)nat_ptr(nat_map_n64(obj))); break;
    default: pp_fault("race_car_object_hit_test: object hit handler outside the static set", callback); break;
    }
}

/* A hit: flag bit 4, the player that hit it, and the type's onHit handler. */
static void hit_record(Target *obj, const ObjectModel *type, s16 player)
{
    obj->flags = (u8)(obj->flags | 4);
    obj->slot = (s8)player;
    if (type->callback != 0)
        object_hit_handler(type->callback, obj);
}

/* race_car_object_hit_test @ 0x800BEAA0 */
void pp_race_car_object_hit_test(s16 player)
{
    const CarData *car;
    ObjNode *node;
    ObjNode *next;
    u32 tree_base;
    u32 keys_base;
    ObjTreeNode tree;
    f32 pos[3];
    u32 idx;
    u32 i;

    if ((gstate & 8) && unk_80156994 == 0)
        return;
    if (game_mode == 6) {
        for (node = obj_pool.active; node != NULL; node = next) {
            Target *obj = node->obj;
            const ObjectModel *type = &object_models[nat_idx(obj->type, 131)];

            next = node->link;
            if (shape_test_pos(type->kind, obj, player)) {
                hit_record(obj, type, player);
                {
                    Pool pool = { obj_pool.doubly, (PoolNode *)obj_pool.active, (PoolNode *)obj_pool.free };

                    pp_pool_node_remove(&pool, (PoolNode *)node);
                    obj_pool.active = (ObjNode *)pool.active;
                    obj_pool.free = (ObjNode *)pool.free;
                }
            }
        }
    }
    car = &NAT_AT(game_car, player);
    pos[0] = car->pos[0];
    pos[1] = car->pos[1];
    pos[2] = car->pos[2];
    tree_base = nat_map_n64(level.object_tree);
    keys_base = nat_map_n64(level.placement_keys);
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
        Target *obj = object_key(keys_base, (u32)tree.first + i);

        if (obj != NULL && (obj->flags & 2) && (obj->flags & 8)) {
            const ObjectModel *type = &object_models[nat_idx(obj->type, 131)];
            s32 shape = type->kind;

            if (shape < 0 || shape > 5)
                continue;
            if (shape <= 2 ? shape_test_pos(shape, obj, player) : shape_test_obj(shape, obj, player))
                hit_record(obj, type, player);
        }
    }
}

/* The pool nodes are heap records the model holds as objects made from typed pointer members of other objects; the pointer of a global block
 * (obj_pool.active) is only resolved to a member, so the thunk makes the head node's object (its link and level object members follow). */
PPRet pp_thunk_race_car_object_hit_test(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    u32 head = nat_peek_u32(0x80151AB8u);

    if (head != 0)
        obj_pool.active = (ObjNode *)nat_obj_at(NAT_SID_ObjNode, head);
    pp_race_car_object_hit_test((s16)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_race_car_object_hit_test = { "race_car_object_hit_test", 0x800BEAA0u, "i", 'v', 32, pp_thunk_race_car_object_hit_test, 'g' };

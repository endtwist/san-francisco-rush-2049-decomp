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
 * switch. The shape tests and the hit handlers are called through the registry by the code addresses in the tables (the shape test gets the
 * player as the address of the original's frame slot, which is what the recorded calls hold). An object type or shape index outside its
 * table is a fault (the original read whatever lay beyond).
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_idx.h"
#include "native/nat_bounds.h"
#include "native/nat_stage.h"
#include "native/nat_buf.h"
#include "native/nat_thunk_b6.h"
#include "rom_calls.h"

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

/* Runs the shape test `shape` (the table word is the code address) on an object with the player slot, the object's position and size: the
 * form of shapes 0 to 2, and the only one the battle pool walk uses. */
static s32 shape_test_pos(s32 shape, Target *obj, u32 player_addr)
{
    return (s32)pp_call_i(arr_80117518[nat_idx(shape, SHAPE_COUNT)], "iiii", "indirect", 4, pp_ai(player_addr), pp_ai(nat_map_n64(&obj->pos[0])), pp_ai(nat_map_n64(&obj->radius)), pp_ai(0));
}

/* The form of shapes 3 to 5: the object and the player slot. */
static s32 shape_test_obj(s32 shape, Target *obj, u32 player_addr)
{
    return (s32)pp_call_i(arr_80117518[nat_idx(shape, SHAPE_COUNT)], "iiii", "indirect", 4, pp_ai(nat_map_n64(obj)), pp_ai(player_addr), pp_ai(0), pp_ai(0));
}

/* The player slot the shape tests read (a halfword at an address): the original's frame slot under the harness (the recording holds it), a four-byte local in N64
 * order in the running game. */
static u32 player_slot(s16 player, u8 *bytes)
{
    if (NAT_HARNESS())
        return NAT_FRAME_ADDR(80, 0);
    bytes[0] = (u8)((u16)player >> 8);
    bytes[1] = (u8)player;
    bytes[2] = 0;
    bytes[3] = 0;
    return nat_local_bytes(bytes, 4);
}

static void player_slot_end(u8 *bytes)
{
    if (!NAT_HARNESS())
        nat_local_release(bytes);
}

/* A hit: flag bit 4, the player that hit it, and the type's onHit handler. */
static void hit_record(Target *obj, const ObjectModel *type, s16 player)
{
    obj->flags = (u8)(obj->flags | 4);
    obj->slot = (s8)player;
    if (type->callback != 0)
        pp_call_v(type->callback, "i", "indirect", 1, pp_ai(nat_map_n64(obj)));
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
    u8 slot_bytes[4];
    u32 player_addr;

    if ((gstate & 8) && unk_80156994 == 0)
        return;
    player_addr = player_slot(player, slot_bytes);
    if (game_mode == 6) {
        for (node = obj_pool.active; node != NULL; node = next) {
            Target *obj = node->obj;
            const ObjectModel *type = &object_models[nat_idx(obj->type, 131)];

            next = node->link;
            if (shape_test_pos(type->kind, obj, player_addr)) {
                hit_record(obj, type, player);
                pool_node_remove(nat_map_n64(&obj_pool), nat_map_n64(node));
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
            player_slot_end(slot_bytes);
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
            if (shape <= 2 ? shape_test_pos(shape, obj, player_addr) : shape_test_obj(shape, obj, player_addr))
                hit_record(obj, type, player);
        }
    }
    player_slot_end(slot_bytes);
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

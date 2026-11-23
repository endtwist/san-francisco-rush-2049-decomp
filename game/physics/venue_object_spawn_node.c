/*
 * venue_object_spawn_node — spawns one level object from a placement record.
 *
 * rec is the placement record (name at +0, matrix +0x10, position +0x34, flags
 * +0x40, key +0x4C). It searches the 122 object descriptors at 0x80117530 for
 * the one whose name is a prefix of the record's name and returns 0 if none
 * matches. Otherwise it returns 1 whether or not it creates anything: it skips
 * the object in some conditions (debug_flags bit 3 with 0x80156994 clear, mode
 * 2 for kind-4 objects when `other` is set, descriptors without flag 0x20) and
 * for the wrong team (names containing "_BW" or "_FW" against 0x80152570). When it does
 * create one it takes a node from the pool at 0x80143FC8, fills it from the
 * descriptor (texture, scale, flags, category counters, position and
 * matrix), makes the scene node under the parent found from the road (or
 * the given parent), and in battle mode runs the node initialiser
 * venue_object_node_activate. The name has nothing to do with a transmission.
 *
 * (venue_object_node_activate, which this function runs in battle mode, is in physics/venue_object_node_activate.c.)
 *
 * ROM: 0x800ABCC8 (1808 bytes)  venue_object_spawn_node
 *
 * Native: the record `rec` is either a placement scene (AnimScene, `scene`) or a model node (ModelNode, `model`: the `src` argument of the original is
 * model != NULL); both begin with the inline name. The new object is a Target made at the address the level pool hands out, the descriptors are rows of
 * object_models[], the category counts venue_pool_count[]. The callees take the object's matrix or position as typed pointers (the level pool is a NatPool, the road boxes are gathered for road_box_scene_find); the string
 * calls are libc's. The node activation is called directly.
 * A descriptor row or a category outside its table is a fault.
 *
 * dc-direct: 0x800AB7D8=physics/venue_object_node_activate.c
 */
#include "pp_rt.h"
#include <string.h>
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_idx.h"
#include "native/nat_bounds.h"
#include "native/nat_stage.h"
#include "native/nat_thunk.h"
#include "native/nat_track_u6.h"
#include "native/nat_host.h"
#include "venue_native.h"
s32 scene_node_create(s32 id, Xform *object, s16 parent, s32 flags);   /* render/scene_node_create.c (the hub contract: the transform the node follows) */
s32 road_box_scene_find(const SceneBoxV *box, const f32 *position);   /* track/road_box_scene_find.c */

void (mat3_copy)(const f32 *src, f32 *dst);
f32 (model_record_f10_get)(s32 key);
void (scene_node_world_pos)(f32 *out, s32 node);
s32 (pp_res_record_find_by_name)(const u8 *name, s8 first, s8 last, s8 complain);
void pp_venue_object_node_activate(Target *node);
s32 pp_venue_object_spawn_node(AnimScene *scene, ModelNode *model, s16 parent, const f32 *pos, s8 index, s32 place, s32 other);

#define DESCRIPTORS 122            /* object descriptors that carry a name (the table has nine float rows after them) */
#define GSTATE_ATTRACT 8u          /* game state bit 3 */
#define GSTATE_BATTLE 4194304u     /* game state bit 22 */
#define MODE_BATTLE 6
#define CATEGORY_SCENE 4
#define CATEGORY_PICKUP 5
#define CATEGORY_COIN 6
#define KIND_BODY 4
#define KIND_PLAIN 6

/* descriptor flags */
#define DESC_POOLED 8
#define DESC_SHARED_HIDDEN 4
#define DESC_VISIBLE_ANYWAY 32
#define DESC_PLACEMENT_STATE 1024
#define DESC_SECOND_PASS 128
#define DESC_NOCOLLIDE 64
#define DESC_BOX_ORIGIN 2048
#define DESC_ATTACHED 768
#define DESC_ONE_PLAYER 256
#define DESC_COUNTED 32768
/* object flags handed to the scene node */
#define NODE_FLAG_ATTACHED 262144u
#define NODE_FLAG_COIN 335872u
#define NODE_FLAG_PLACEMENT 32768u
#define NODE_FLAG_SOLID 4194304u
#define SCENE_FLAG_DETAILED 32

static const f32 identity[9] = { 1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f };   /* the 3x3 identity at 0x8011418C */

/* Does the (NUL terminated) name contain `needle`? */
static s32 name_contains(const u8 *name, const char *needle)
{
    u32 found = 0;

    found = strstr((const char *)name, needle) != NULL;
    return found != 0;
}

_Static_assert(sizeof(LevelObjPool) == sizeof(NatPool) && offsetof(LevelObjPool, active) == offsetof(NatPool, active) && offsetof(LevelObjPool, free) == offsetof(NatPool, free) &&
               offsetof(LevelObjPool, doubly) == offsetof(NatPool, doubly), "LevelObjPool is not a NatPool");
_Static_assert(sizeof(ObjPool) == sizeof(NatPool) && offsetof(ObjPool, active) == offsetof(NatPool, active) && offsetof(ObjPool, free) == offsetof(NatPool, free) &&
               offsetof(ObjPool, doubly) == offsetof(NatPool, doubly), "ObjPool is not a NatPool");

/* Is the name prefixed by the descriptor's name? */
static s32 name_has_prefix(const u8 *name, const u8 *prefix)
{
    s32 differs = 0;

    differs = strncmp((const char *)name, (const char *)prefix, strlen((const char *)prefix)) != 0;
    return differs == 0;
}

/* The model key of a resource record found by name (the descriptor's file name), looked up in the current language. */
static s32 record_key(const u8 *file)
{
    s32 key = 0;

    key = (pp_res_record_find_by_name)(file, 0, (s8)(lang.language - 1), 1);
    return key;
}

static f32 model_size(s32 key)
{
    f32 size = 0.0f;

    size = (model_record_f10_get)(key);
    return size;
}

/* venue_object_spawn_node @ 0x800ABCC8 */
s32 pp_venue_object_spawn_node(AnimScene *scene, ModelNode *model, s16 parent, const f32 *pos, s8 index, s32 place, s32 other)
{
    const u8 *name = model != NULL ? model->name : scene->name;
    u32 flags = model != NULL ? model->flags : 0;
    s32 i;

    for (i = 0; i < DESCRIPTORS; i++) {
        const ObjectModel *md = &object_models[i];
        Target *node;
        u16 mflags;
        s32 category;
        s32 team;
        s32 res;

        if (!name_has_prefix(name, md->name))
            continue;
        if ((gstate & GSTATE_ATTRACT) && !expansion_pak)
            return 1;
        if (game_mode == 2 && md->kind == KIND_BODY && other)
            return 1;
        if (!expansion_pak && !(md->flags & DESC_VISIBLE_ANYWAY))
            return 1;
        if (!(md->flags & ~DESC_SHARED_HIDDEN))
            return 1;
        team = -1;
        if (name_contains(name, "_BW"))
            team = 1;
        if (name_contains(name, "_FW"))
            team = 0;
        if ((hhigh && team == 0) || (!hhigh && team == 1))
            return 1;
        node = venue_object_at(nat_map_n64(nat_pool_alloc((NatPool *)&level_obj_pool)));
        if (node == NULL)
            return 1;
        mflags = md->flags;
        category = md->category;
        if (mflags & DESC_POOLED)
            venue_pool_count[nat_idx(category, VENUE_CATEGORIES)]++;
        if (mflags & DESC_COUNTED)
            movcoll_body_slots = movcoll_body_slots + 1;
        node->key = record_key(md->file);
        node->type = (s16)i;
        node->slot = -1;
        node->base_texture = md->shape;
        node->texture = md->shape;
        node->index = index;
        node->state = 0;
        node->voice = -1;
        node->phase = 0.0f;
        if (mflags & DESC_PLACEMENT_STATE)
            node->data = (TargetData *)(model != NULL ? (void *)model : (void *)scene);
        if (mflags & DESC_SECOND_PASS)
            flags = flags | NODE_FLAG_PLACEMENT;
        if (md->flags & DESC_NOCOLLIDE)
            flags = flags | NODE_FLAG_SOLID;
        if (!(mflags & DESC_SHARED_HIDDEN))
            node->flags = category == CATEGORY_PICKUP ? 0 : 2;
        else
            node->flags = 0;
        if (category == CATEGORY_SCENE && model != NULL)
            node->flags = (u8)(node->flags | 16);
        if (category == CATEGORY_COIN) {
            if (name_contains(name, "GOLD")) {
                node->flags = (u8)(node->flags | 64);
                gold_coin_count = gold_coin_count + 1;
            } else {
                plain_coin_count = plain_coin_count + 1;
            }
        }
        if (place) {
            const f32 *from = model != NULL ? model->pos : pos;

            node->soundPos[0] = from[0];
            node->soundPos[1] = from[1];
            node->soundPos[2] = from[2];
            if (model != NULL)
                (mat3_copy)(model->matrix, node->uv);
            else
                (mat3_copy)(identity, node->uv);
            if (mflags & DESC_BOX_ORIGIN) {
                flags = flags | NODE_FLAG_ATTACHED;
                res = -1;
            } else if (parent == -2) {
                {
                    SceneBoxV *boxes = nt_scene_boxes_gather(4096);

                    res = road_box_scene_find(boxes, pos);
                    nt_scene_boxes_free(boxes);
                }
            } else {
                res = parent;
            }
            if (category == CATEGORY_COIN) {
                res = -1;
                (mat3_copy)(identity, node->uv);
                flags = flags | NODE_FLAG_COIN;
            }
            if (num_humans < 2 || !(mflags & DESC_ONE_PLAYER))
                node->node = scene_node_create(node->key, (Xform *)node->uv, (s16)res, (s32)flags);
            if ((mflags & DESC_ATTACHED) && res >= 0) {
                const Xform *owner = NAT_AT(models, res).obj;

                node->soundPos[0] = node->soundPos[0] - owner->pos_x;
                node->soundPos[1] = node->soundPos[1] - owner->pos_y;
                node->soundPos[2] = node->soundPos[2] - owner->pos_z;
            }
            if (category == CATEGORY_SCENE && model_size(node->key) < 5.0e1f)
                NAT_AT(models, node->node).flags |= SCENE_FLAG_DETAILED;
            (scene_node_world_pos)(node->pos, node->node);
        }
        if (md->value == -1.0f)
            node->radius = model_size(node->key);
        else
            node->radius = md->value;
        if (md->kind != KIND_PLAIN)
            node->flags = (u8)(node->flags | 8);
        if (model != NULL)
            node->key = model->key;
        else if (category == CATEGORY_SCENE)
            node->key = venue_scene_key(venue_scene(index));
        if (gstate & GSTATE_BATTLE) {
            if (game_mode == MODE_BATTLE) {
                ObjNode *entry = (ObjNode *)nat_pool_alloc((NatPool *)&obj_pool);

                entry->obj = node;
            }
            pp_venue_object_node_activate(node);
        }
        return 1;
    }
    return 0;
}

PPRet pp_thunk_venue_object_spawn_node(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    {
        u32 rec = a[0].v.i;
        f32 pos[3] = { 0.0f, 0.0f, 0.0f };
        s8 index = (s8)a[4].v.i;

        if (a[3].v.i != 0) {
            ModelNode *model = (ModelNode *)nat_obj_at(NAT_SID_ModelNode, rec);

            r.i = (u32)pp_venue_object_spawn_node(NULL, model, (s16)a[1].v.i, pos, index, (s32)a[5].v.i, (s32)a[6].v.i);
        } else {
            AnimScene *scene = (AnimScene *)nat_obj_at(NAT_SID_AnimScene, rec);

            if (a[2].v.i != 0) {
                pos[0] = nt_rdf(a[2].v.i);
                pos[1] = nt_rdf(a[2].v.i + 4);
                pos[2] = nt_rdf(a[2].v.i + 8);
            }
            r.i = (u32)pp_venue_object_spawn_node(scene, NULL, (s16)a[1].v.i, pos, index, (s32)a[5].v.i, (s32)a[6].v.i);
        }
    }
    return r;
}
const PPPortInfo pp_info_venue_object_spawn_node = { "venue_object_spawn_node", 0x800ABCC8u, "iiiiiii", 'i', 32, pp_thunk_venue_object_spawn_node, 'g' };

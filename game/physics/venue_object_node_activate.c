/*
 * venue_object_node_activate — initialises a world object node from its metadata
 * record.
 *
 * Looks up the node's 48-byte metadata record (table 0x80117530) and
 * assigns the node's state from its category (a per-category cursor that
 * advances by the category's entry size). A node with a texture index
 * gets its scene record id from the table at 0x801427C0. When metadata
 * flag 2 is set an animation record is taken from the effect free list,
 * given the metadata's animation data and linked at the head of the list
 * at 0x801391F0 (calling the metadata callback when flag 4 is set). With
 * flag 0x4000 it calls the metadata callback, or for a node with flag
 * bit 16 sets up a moving collision body from the node's transform. The
 * name is the original's; nothing here computes torque.
 *
 * ROM: 0x800AB7D8 (896 bytes)
 * ROM: none (C helper)  sound_node_state_assign
 *
 * Native: the node is a Target (venue_native.h) and its descriptor a row of object_models[]; the animation record is an EffectNode pushed on `freelist`
 * (the head of the active effect list), the category 4 state record a VenueSceneRef, the category 5 slots VenueSlot records made at their addresses, the
 * moving-collision body a MovcollBody of movcoll_bodies. The records of the other categories are only addressed (venue_record_after), never read. The
 * callbacks are called through the registry by the code address in the descriptor, as race_car_object_hit_test does; the callees that take the node's
 * matrix and position (mat3_copy, movcoll_body_set) are NAT_CALLs. A descriptor index or a category outside its table is a fault; a category 5 search that
 * finds no free slot among the 16 takes the record after the last, as the original does.
 *
 * dc-const: 80118DFC=0,80118E00=0,80118E04=0   (the body's velocity, three ROM zeros at 0x80118DFC)
 */
#include "pp_rt.h"
#include "rom_calls.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_idx.h"
#include "native/nat_bounds.h"
#include "native/nat_stage.h"
#include "movcoll_native.h"
#include "venue_native.h"

void (mat3_copy)(const f32 *src, f32 *dst);
void (movcoll_body_set)(s32 index, const f32 *vel, const f32 *pos, const f32 *mat);
EffectNode *(effect_node_alloc)(void);
void pp_venue_object_node_activate(Target *node);

#define GSTATE_BATTLE 4194304u     /* game state bit 22 */
#define CATEGORY_SCENE 4
#define CATEGORY_PICKUP 5
#define CATEGORY_NONE 7
#define KIND_BODY 4                /* descriptor kind: the object has a moving collision body */
#define SLOT_COUNT 16

/* the 3x3 identity at 0x8011418C (ROM data) */
static const f32 identity[9] = { 1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f };

/* Gives the node the state record of its category (the cursor of the category's pool, which then advances by one record, or the record of the static table),
 * and for an object with a moving body the next body of the table, set to the object's shape record, still and upright. */
static void sound_node_state_assign(Target *node, const ObjectModel *md, s32 category)
{
    const u32 c = nat_idx(category, VENUE_CATEGORIES);

    if (!(gstate & GSTATE_BATTLE)) {
        if (md->flags & 8) {
            node->data = (TargetData *)venue_pool_next.p[c];
            if (!(node->flags & 16) && category == CATEGORY_SCENE) {
                VenueSceneRef *ref = (VenueSceneRef *)nat_obj_at(NAT_SID_VenueSceneRef, nat_map_n64(node->data));

                ref->scene = venue_scene(node->index);
                if (ref->scene->flags & 16)
                    node->flags = (u8)(node->flags & ~8);
            }
            venue_pool_next.p[c] = venue_record_after(venue_pool_next.p[c], category, 1);
        } else if (category != CATEGORY_NONE) {
            node->data = (TargetData *)venue_record_after(venue_static_state.p[c], category, md->element);
        }
        if (md->kind == KIND_BODY) {
            MovcollBody *body;
            s32 i;

            node->index = (s8)movcoll_body_count;
            movcoll_body_count = movcoll_body_count + 1;
            body = movcoll_body(node->index);
            NAT_CALL(mat3_copy(0x8011418Cu, nat_map_n64(&body->m[0])), (mat3_copy)(identity, body->m));
            for (i = 0; i < 3; i++) {
                body->vel[i] = 0.0f;
                body->pos[i] = 0.0f;
            }
            body->record = &movcoll_recs[nat_idx(pp_f2i_s32(NAT_AT(object_models, node->type).value), 11)];
        }
    } else if ((md->flags & 8) && md->category == CATEGORY_PICKUP) {
        s32 index;
        VenueSlot *slot = NULL;

        for (index = 0; index < SLOT_COUNT; index++) {
            slot = venue_pickup_slot(index);
            if (!slot->active && slot->object[0] == -1 && slot->object[1] == -1 && slot->object[2] == -1)
                break;
        }
        if (index == SLOT_COUNT)
            slot = venue_pickup_slot(SLOT_COUNT);
        slot->active = 1;
        node->data = (TargetData *)venue_record_after(venue_pool_next.p[c], category, index);
    }
}

/* venue_object_node_activate @ 0x800AB7D8 */
void pp_venue_object_node_activate(Target *node)
{
    const ObjectModel *md = &NAT_AT(object_models, node->type);
    s32 category = md->category;

    sound_node_state_assign(node, md, category);
    if (node->texture != -1)
        NAT_AT(models, (s16)node->node).id = NAT_AT(texframes, node->texture).tex_id_0;
    if (md->flags & 2) {
        EffectNode *animation = NULL;
        u32 animation_n64 = 0;

        NAT_CALL(animation_n64 = (u32)effect_node_alloc(),
                 animation = (effect_node_alloc)(),
                 animation = animation_n64 ? (EffectNode *)nat_ptr(animation_n64) : NULL);
        if (animation != NULL) {
            animation->count = 0;
            animation->unk_14 = md->animation;
            animation->link = node;
            animation->value = 0.0f;
            animation->next = freelist;
            freelist = animation;
            if ((md->flags & 4) && md->callback != 0)
                pp_call_v(md->callback, "i", "indirect", 1, pp_ai(nat_map_n64(node)));
        }
    }
    if (md->flags & 16384) {
        if ((node->flags & 16) == 0) {
            pp_call_v(md->callback, "i", "indirect", 1, pp_ai(nat_map_n64(node)));
        } else {
            f32 velocity[3] = { 0.0f, 0.0f, 0.0f };

            NAT_STAGE_F32V(NAT_FRAME_ADDR(16, 0), velocity, 3);
            NAT_CALL(movcoll_body_set((s32)node->index, NAT_FRAME_ADDR(16, 0), nat_map_n64(&node->pos[0]), nat_map_n64(&node->uv[0])),
                     (movcoll_body_set)(node->index, velocity, node->pos, node->uv));
        }
    }
}

PPRet pp_thunk_venue_object_node_activate(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    pp_venue_object_node_activate(venue_object_at(a[0].v.i));
    return r;
}
const PPPortInfo pp_info_venue_object_node_activate = { "venue_object_node_activate", 0x800AB7D8u, "i", 'v', 32, pp_thunk_venue_object_node_activate, 'g' };

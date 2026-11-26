/*
 * venue_object_node_activate -- initialises a world object node from its metadata record.
 *
 * Looks up the node's metadata record (a row of object_models[]) and assigns the node's state from its category (a per-category cursor that advances
 * by the category's entry size). A node with a texture index gets its scene record id from texframes. When metadata flag 2 is set an animation
 * record (an EffectNode) is taken from the effect free list, given the metadata's animation data and linked at the head of the active effect list
 * (freelist) (calling the metadata callback when flag 4 is set). With flag 0x4000 it calls the metadata callback, or for a node with flag bit 16 sets
 * up a moving collision body (a MovcollBody of movcoll_bodies) from the node's transform.
 *
 * The node is a Target (venue_native.h), the category 4 state record a VenueSceneRef, the category 5 slots VenueSlot records. The records of the
 * other categories are only addressed (venue_record_after), never read. The callbacks run through object_hit_handler by the code address word of the
 * descriptor (race/object_hit.h). A descriptor index or a category outside its table is a fault; a category 5 search that finds no free slot among
 * the 16 takes the record after the last.
 *
 * ROM: 0x800AB7D8
 */
#include "native/nat_bounds.h"
#include "movcoll_native.h"
#include "venue_native.h"
#include "race/object_hit.h"

void mat3_copy(const f32 *src, f32 *dst);
void movcoll_body_set(s32 index, const f32 *vel, const f32 *pos, const f32 *mat);
EffectNode *effect_node_alloc(void);
void pp_venue_object_node_activate(Target *node);

#define GSTATE_BATTLE 4194304u     /* game state bit 22 */
#define CATEGORY_SCENE 4
#define CATEGORY_PICKUP 5
#define CATEGORY_NONE 7
#define KIND_BODY 4                /* descriptor kind: the object has a moving collision body */
#define SLOT_COUNT 16

/* the 3x3 identity */
static const f32 identity[9] = { 1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f };

/* Gives the node the state record of its category (the cursor of the category's pool, which then advances by one record, or the record of the static table),
 * and for an object with a moving body the next body of the table, set to the object's shape record, still and upright. */
static void sound_node_state_assign(Target *node, const ObjectModel *md, s32 category)
{
    const u32 c = nat_idx(category, VENUE_CATEGORIES);

    if (!(gstate & GSTATE_BATTLE)) {
        if (md->flags & 8) {
            node->data = (TargetData *)venue_record_after(venue_pool_next.p[c], category, 0);
            if (!(node->flags & 16) && category == CATEGORY_SCENE) {
                VenueSceneRef *ref = (VenueSceneRef *)nat_obj_at(NAT_SID_VenueSceneRef, nat_map_n64(node->data));

                ref->scene = venue_scene(node->index);
                if (ref->scene->flags & 16)
                    node->flags = (u8)(node->flags & ~8);
            }
            venue_pool_next.p[c] = nat_map_host(venue_record_n64_after(venue_pool_next.p[c], category, 1));   /* the cursor: an address, no record */
        } else if (category != CATEGORY_NONE) {
            node->data = (TargetData *)venue_record_after(venue_static_state.p[c], category, md->element);
        }
        if (md->kind == KIND_BODY) {
            MovcollBody *body;
            s32 i;

            node->index = (s8)movcoll_body_count;
            movcoll_body_count = movcoll_body_count + 1;
            body = movcoll_body(node->index);
            mat3_copy(identity, body->m);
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

void pp_venue_object_node_activate(Target *node)
{
    const ObjectModel *md = &NAT_AT(object_models, node->type);
    s32 category = md->category;

    sound_node_state_assign(node, md, category);
    if (node->texture != -1)
        NAT_AT(models, (s16)node->node).id = NAT_AT(texframes, node->texture).res_id;
    if (md->flags & 2) {
        EffectNode *animation = effect_node_alloc();

        if (animation != NULL) {
            animation->count = 0;
            animation->callback = md->animation;
            animation->link = node;
            animation->value = 0.0f;
            animation->next = freelist;
            freelist = animation;
            if ((md->flags & 4) && md->callback != 0)
                object_hit_handler(md->callback, node);
        }
    }
    if (md->flags & 16384) {
        if ((node->flags & 16) == 0) {
            object_hit_handler(md->callback, node);
        } else {
            f32 velocity[3] = { 0.0f, 0.0f, 0.0f };

            movcoll_body_set(node->index, velocity, node->pos, node->uv);
        }
    }
}

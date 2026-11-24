/*
 * target_hit_stationary_start — starts the reaction of a target that stays in place.
 *
 * Sets the target state to 12 and allocates an effect node using the type's callback with the timer from target_hit_stationary_time. Clears flag bits
 * 1 and 2, links the node into freelist and plays the hit sound.
 *
 * ROM: 0x8010DAF8 (192 bytes)
 */
#include "native/nat_idx.h"
#include "native/types.h"
EffectNode *effect_node_alloc(void);
s32 pp_car_sfx_play_at(s32 sound, s32 slot, const f32 *position, u8 mode);

void pp_target_hit_stationary_start(Target *t);

void pp_target_hit_stationary_start(Target *t)
{
    const ObjectModel *info = &object_models[nat_idx(t->type, 131)];
    EffectNode *node;

    t->state = 12;
    node = effect_node_alloc();
    if (node != NULL) {
        node->count = 0;
        node->callback = info->animation;
        node->link = t;
        node->value = target_hit_stationary_time;
        t->flags = (u8)(t->flags & 0xF9);
        node->next = freelist;
        freelist = node;
        pp_car_sfx_play_at((u32)info->trackA, (s32)t->slot, t->soundPos, 2);
    }
}

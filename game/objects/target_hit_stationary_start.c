/*
 * target_hit_stationary_start — starts the reaction of a target that stays in place.
 *
 * Sets the target state (+90) to 12 and allocates an effect node using the
 * type's callback with the timer from 0x801249C0. Clears flag bits 1 and 2,
 * links the node into 0x801391F0 and plays the hit sound.
 *
 * ROM: 0x8010DAF8 (192 bytes)
 * Native: the target is a Target record (heap object), its effect node an EffectNode; the object model table entry is read through object_models; the node pool and sounds are registry callees.
 */
#include "pp_rt.h"
#include "native/nat_idx.h"
#include "native/types.h"
#include "native/nat.h"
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

PPRet pp_thunk_target_hit_stationary_start(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_target_hit_stationary_start((Target *)nat_obj_at(NAT_SID_Target, a[0].v.i));
    return r;
}
const PPPortInfo pp_info_target_hit_stationary_start = { "target_hit_stationary_start", 0x8010DAF8u, "i", 'v', 32, pp_thunk_target_hit_stationary_start, 'g' };

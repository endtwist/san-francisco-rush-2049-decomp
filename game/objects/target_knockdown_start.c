/*
 * target_knockdown_start — starts the knock-down of a hit target.
 *
 * Sets the target state (+90) to 7 and allocates an effect node using the type's
 * callback with the timer from 0x801249BC. The target's direction is the car
 * velocity times 0.125, normalised into the target matrix. Clears flag bits 1
 * and 2, links the node into 0x801391F0 and plays the hit sound.
 *
 * ROM: 0x8010D9CC (300 bytes)
 * Native: Target and EffectNode records; the direction handed to LookInDir is a local with a pseudo address.
 */
#include "pp_rt.h"
#include "native/nat_idx.h"
#include "native/types.h"
#include "native/nat.h"
#include "rom_calls.h"
#include "native/nat_buf.h"
s32 pp_car_sfx_play_at(s32 sound, s32 slot, const f32 *position, u8 mode);

void pp_target_knockdown_start(Target *t);

void pp_target_knockdown_start(Target *t)
{
    const ObjectModel *info = &object_models[nat_idx(t->type, 131)];
    EffectNode *node;

    t->state = 7;
    node = (EffectNode *)nat_map_host(effect_node_alloc());
    if (node != NULL) {
        const CarData *car;
        f32 dir[3];
        u32 dir_addr;

        node->count = 0;
        node->unk_14 = info->animation;
        node->link = t;
        node->value = unk_801249BC;
        car = &game_car[nat_idx(t->slot, 6)];
        dir[0] = car->dir_14[0] * 0.125f;
        dir[1] = car->dir_14[1] * 0.125f;
        dir[2] = car->dir_14[2] * 0.125f;
        dir_addr = nat_local_addr(dir, sizeof dir);
        LookInDir(dir_addr, nat_map_n64(t->uv));
        nat_local_release(dir);
        t->flags = (u8)(t->flags & ~6);
        node->next = freelist;
        freelist = node;
        pp_car_sfx_play_at((u32)info->trackA, (s32)t->slot, t->soundPos, 2);
    }
}

PPRet pp_thunk_target_knockdown_start(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_target_knockdown_start((Target *)nat_obj_at(NAT_SID_Target, a[0].v.i));
    return r;
}
const PPPortInfo pp_info_target_knockdown_start = { "target_knockdown_start", 0x8010D9CCu, "i", 'v', 32, pp_thunk_target_knockdown_start, 'g' };

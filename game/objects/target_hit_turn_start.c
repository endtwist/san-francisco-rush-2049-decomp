/*
 * target_hit_turn_start — starts the turn reaction of a hit target.
 *
 * Sets the target state (+90) to 7 and allocates an effect node that runs the
 * type's visual callback (table entry at 0x80117530 + type * 48, +12) with a
 * frame time of 1/30. If the hitting car's velocity points along the target's
 * direction the target matrix is turned half a circle about y. Clears flag
 * bits 2 and 4, links the node into the active list 0x801391F0 and plays the
 * type's hit sound.
 *
 * ROM: 0x8010DBB8 (324 bytes)
 * Native: Target and EffectNode records; the car is game_car[slot] (a slot outside the six cars is a fault).
 */
#include "pp_rt.h"
#include "native/nat_idx.h"
#include "native/types.h"
#include "native/nat.h"
#include "rom_calls.h"
#undef mat3_rotate_y
void mat3_rotate_y(f32 angle, f32 (*uv)[3]);
s32 pp_car_sfx_play_at(s32 sound, s32 slot, const f32 *position, u8 mode);

void pp_target_hit_turn_start(Target *t);

void pp_target_hit_turn_start(Target *t)
{
    const ObjectModel *info = &object_models[nat_idx(t->type, 131)];
    const CarData *car;
    EffectNode *v;
    f32 dot;

    t->state = 7;
    v = (EffectNode *)nat_map_host(effect_node_alloc());
    if (v == NULL)
        return;
    v->count = 0;
    v->unk_14 = info->animation;
    v->link = t;
    v->value = 0.0333333f;
    car = &game_car[nat_idx(t->slot, 6)];
    dot = (car->dir_14[0] * t->uv[6] + car->dir_14[1] * t->uv[7]) + car->dir_14[2] * t->uv[8];
    if (dot > 0.0f)
        mat3_rotate_y(3.1415927f, (f32 (*)[3])t->uv);
    t->flags = (u8)(t->flags & ~6);
    v->next = freelist;
    freelist = v;
    pp_car_sfx_play_at((u32)object_models[nat_idx(t->type, 131)].trackA, (s32)t->slot, t->soundPos, 2);
}

PPRet pp_thunk_target_hit_turn_start(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_target_hit_turn_start((Target *)nat_obj_at(NAT_SID_Target, a[0].v.i));
    return r;
}
const PPPortInfo pp_info_target_hit_turn_start = { "target_hit_turn_start", 0x8010DBB8u, "i", 'v', 32, pp_thunk_target_hit_turn_start, 'g' };

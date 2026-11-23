/*
 * target_visual_start — starts the visual reaction of a target.
 *
 * Allocates an effect node running the type's callback (frame time 1/30), sets
 * the target state (+90) to 4 and clears flag bits 2 and 4. The car's velocity
 * is normalised into a matrix (PointInDir) which is copied into the target's
 * matrix at +20. The node is linked into the effect list (freelist) and the hit sound plays.
 *
 * ROM: 0x8010E72C (252 bytes)  target_visual_start
 * ROM: none (C helper)  PointInDir
 * Native: Target and EffectNode records; PointInDir was LookInDir on the matrix local (its callee fills the local, which then goes to the target by mat3_copy).
 */
#include "pp_rt.h"
#include "native/nat_idx.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_buf.h"
EffectNode *effect_node_alloc(void);
void LookInDir(const f32 *dir, f32 (*m)[3]);
void mat3_copy(const f32 *src, f32 *dst);
s32 pp_car_sfx_play_at(s32 sound, s32 slot, const f32 *position, u8 mode);

void pp_target_visual_start(Target *t);

void pp_target_visual_start(Target *t)
{
    const ObjectModel *info = &object_models[nat_idx(t->type, 131)];
    const CarData *car;
    EffectNode *v;
    f32 uvs[9];

    v = effect_node_alloc();
    if (v == NULL)
        return;
    v->count = 0;
    v->unk_14 = info->animation;
    v->link = t;
    v->value = 0.0333333f;
    t->state = 4;
    t->flags = (u8)(t->flags & ~6);
    car = &game_car[nat_idx(t->slot, 6)];
    LookInDir(car->dir_14, (f32 (*)[3])uvs);
    mat3_copy(uvs, t->uv);
    v->next = freelist;
    freelist = v;
    pp_car_sfx_play_at((u32)info->trackA, (s32)t->slot, t->soundPos, 2);
}

PPRet pp_thunk_target_visual_start(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_target_visual_start((Target *)nat_obj_at(NAT_SID_Target, a[0].v.i));
    return r;
}
const PPPortInfo pp_info_target_visual_start = { "target_visual_start", 0x8010E72Cu, "i", 'v', 32, pp_thunk_target_visual_start, 'g' };

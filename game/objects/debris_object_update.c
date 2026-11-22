/*
 * debris_object_update — effect-node callback of a piece of debris.
 *
 * With mode 0 the node is freed. Nothing happens while 0x801170FC is non-zero.
 * Each frame the model's velocity (phys +12) is changed by the vector at
 * 0x80121DDC times 0.15 and added to its position, the angular velocity scaled
 * by the frame time (0x8002EB94) rotates the model's UV matrix, and the node
 * timer (+16) counts down. At zero debris_remove frees the scene node (when
 * the kind's flag 0x2000 is set), its pool entry and the effect node.
 *
 * ROM: 0x8010E4E4 (432 bytes)  debris_object_update
 * ROM: none (C helper)  debris_remove
 *
 * Native: the node's link is the model record (TexAnimModel, made at its address: scene node id, kind, matrix, position, the data word); the data word points
 * at the physics record, two AngleVec (the angular velocity, and the velocity 12 bytes on). rotateuv is a registry call that takes the address of the scaled
 * angles: they go through the frame slot of the unconverted port (40-byte frame, offset 24; audio/nat_frame.h), which disappears when rotateuv takes the local.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "native/nat_args.h"
#include "audio/nat_frame.h"
#include "rom_calls.h"
#undef effect_node_free
#undef scene_node_free
void effect_node_free(EffectNode *node, s32 unlink);
void scene_node_free(s16 index, s32 free_children, s32 free_siblings);

static void pp_debris_remove(EffectNode *obj, TexAnimModel *m, const ObjectModel *k);
void pp_debris_object_update(EffectNode *obj, s16 mode);

static void pp_debris_remove(EffectNode *obj, TexAnimModel *m, const ObjectModel *k)
{
    if (k->flags & 8192)
        scene_node_free(m->id, 0, 0);
    pool_node_remove(0x80143FC8u, nat_map_n64(m));
    effect_node_free(obj, 1);
}

/* debris_object_update @ 0x8010E4E4 */
void pp_debris_object_update(EffectNode *obj, s16 mode)
{
    TexAnimModel *m;
    AngleVec *w;
    AngleVec *v;
    u32 angles;
    u32 phys;

    if (mode == 0) {
        effect_node_free(obj, 1);
        return;
    }
    if (walk_disable != 0)
        return;
    m = (TexAnimModel *)nat_obj_at(NAT_SID_TexAnimModel, nat_map_n64(obj->link));
    phys = nat_map_n64(m->data);
    w = (AngleVec *)nat_obj_at(NAT_SID_AngleVec, phys);
    v = (AngleVec *)nat_obj_at(NAT_SID_AngleVec, phys + 12);
    v->v[0] = v->v[0] + arr_80121DDC[0] * 0.15f;
    m->pos[0] = m->pos[0] + (v->v[0] + arr_80121DDC[0] * 0.15f);
    v->v[1] = v->v[1] + arr_80121DDC[1] * 0.15f;
    m->pos[1] = m->pos[1] + (v->v[1] + arr_80121DDC[1] * 0.15f);
    v->v[2] = v->v[2] + arr_80121DDC[2] * 0.15f;
    m->pos[2] = m->pos[2] + (v->v[2] + arr_80121DDC[2] * 0.15f);
    angles = nat_map_n64(NAT_FRAME_SLOT(40, 24));
    nat_st_f32(angles + 0, w->v[0] * tick_dt);
    nat_st_f32(angles + 4, w->v[1] * tick_dt);
    nat_st_f32(angles + 8, w->v[2] * tick_dt);
    rotateuv(angles, nat_map_n64(&m->mat[0]));
    obj->value = obj->value - tick_dt;
    if (obj->value <= 0.0f)
        pp_debris_remove(obj, m, &NAT_AT(object_models, m->type));
}

PPRet pp_thunk_debris_object_update(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_debris_object_update((EffectNode *)nat_obj_at(NAT_SID_EffectNode, a[0].v.i), (s16)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_debris_object_update = { "debris_object_update", 0x8010E4E4u, "ii", 'v', 32, pp_thunk_debris_object_update, 'g' };

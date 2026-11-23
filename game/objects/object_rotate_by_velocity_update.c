/*
 * object_rotate_by_velocity_update — effect-node callback that spins a model.
 *
 * With arg1 == 0 the node is freed. While walk_disable is 0 the model's angular
 * velocity (three floats at its +108) scaled by the frame time (tick_dt)
 * rotates the model's UV matrix (+20).
 *
 * ROM: 0x8010E694 (152 bytes)
 * Native: the node's link is the model record (a Target, the level object); its data word is an N64 address of the vector (AngleVec). rotateuv takes
 * the scaled angles as a local array.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_args.h"
void pp_rotateuv(const f32 *angles, f32 *mat);
void effect_node_free(EffectNode *node, s32 unlink);

void pp_object_rotate_by_velocity_update(EffectNode *node, s16 mode);

void pp_object_rotate_by_velocity_update(EffectNode *node, s16 mode)
{
    Target *model;   /* the level object the node drives (a Target: its uv matrix and its data word) */
    const AngleVec *vel;
    f32 angles[3];

    if (mode == 0) {
        effect_node_free(node, 1);
        return;
    }
    if (walk_disable == 0) {
        model = (Target *)node->link;
        vel = (const AngleVec *)nat_obj_at(NAT_SID_AngleVec, nat_map_n64(model->data));
        angles[0] = vel->v[0] * tick_dt;
        angles[1] = vel->v[1] * tick_dt;
        angles[2] = vel->v[2] * tick_dt;
        pp_rotateuv(angles, model->uv);
    }
}

PPRet pp_thunk_object_rotate_by_velocity_update(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    EffectNode *node = (EffectNode *)nat_obj_at(NAT_SID_EffectNode, a[0].v.i);

    if (node->link != NULL && nat_is_token(node->link))   /* an imported node: its link names the level object by address */
        node->link = nat_obj_at(NAT_SID_Target, nat_map_n64(node->link));
    pp_object_rotate_by_velocity_update(node, (s16)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_object_rotate_by_velocity_update = { "object_rotate_by_velocity_update", 0x8010E694u, "ii", 'v', 32, pp_thunk_object_rotate_by_velocity_update, 'g' };

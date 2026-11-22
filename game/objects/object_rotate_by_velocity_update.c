/*
 * object_rotate_by_velocity_update — effect-node callback that spins a model.
 *
 * With arg1 == 0 the node is freed. While 0x801170FC is 0 the model's angular
 * velocity (three floats at its +108) scaled by the frame time (0x8002EB94)
 * rotates the model's UV matrix (+20).
 *
 * ROM: 0x8010E694 (152 bytes)
 * Native: the node's link is the model record (TexAnimModel, made at its address); its data word is an N64 address of the vector (AngleVec). rotateuv is
 * still a registry call that takes the address of the scaled angles: they go through the frame slot of the unconverted port (16-byte frame, offset 0;
 * audio/nat_frame.h), which disappears when rotateuv takes the local.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_args.h"
#include "audio/nat_frame.h"
#include "rom_calls.h"
#undef effect_node_free
void effect_node_free(EffectNode *node, s32 unlink);

void pp_object_rotate_by_velocity_update(EffectNode *node, s16 mode);

void pp_object_rotate_by_velocity_update(EffectNode *node, s16 mode)
{
    TexAnimModel *model;
    const AngleVec *vel;
    u32 angles;

    if (mode == 0) {
        effect_node_free(node, 1);
        return;
    }
    if (walk_disable == 0) {
        model = (TexAnimModel *)nat_obj_at(NAT_SID_TexAnimModel, nat_map_n64(node->link));
        vel = (const AngleVec *)nat_obj_at(NAT_SID_AngleVec, nat_map_n64(model->data));
        angles = nat_map_n64(NAT_FRAME_SLOT(16, 0));
        nat_st_f32(angles + 0, vel->v[0] * tick_dt);
        nat_st_f32(angles + 4, vel->v[1] * tick_dt);
        nat_st_f32(angles + 8, vel->v[2] * tick_dt);
        rotateuv(angles, nat_map_n64(&model->mat[0]));
    }
}

PPRet pp_thunk_object_rotate_by_velocity_update(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_object_rotate_by_velocity_update((EffectNode *)nat_obj_at(NAT_SID_EffectNode, a[0].v.i), (s16)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_object_rotate_by_velocity_update = { "object_rotate_by_velocity_update", 0x8010E694u, "ii", 'v', 32, pp_thunk_object_rotate_by_velocity_update, 'g' };

/*
 * object_rotate_countdown_update — effect-node callback that spins a model for a fixed number of frames.
 *
 * With arg1 == 0 the node is freed. While walk_disable is 0, a frame counter
 * (s16 at model +90) that is not zero counts down and the model's UV matrix
 * (+20) is rotated by the rotation vector at its +108. When the counter is 0
 * the node is freed.
 *
 * ROM: 0x8010E828 (140 bytes)
 * Native: the node's link is the model record (a Target, the level object); its data word is the address of the rotation vector, which is only
 * handed on to rotateuv. As in the original, a node with arg1 == 0 is freed and then goes on to the counter test.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_args.h"
void pp_rotateuv(const f32 *angles, f32 *mat);
void effect_node_free(EffectNode *node, s32 unlink);

void pp_object_rotate_countdown_update(EffectNode *node, s16 mode);

void pp_object_rotate_countdown_update(EffectNode *node, s16 mode)
{
    Target *model;   /* the level object the node drives (a Target: its uv matrix, its frame counter in state, its data word) */
    s16 count;

    if (mode == 0)
        effect_node_free(node, 1);
    if (walk_disable == 0) {
        model = (Target *)node->link;
        count = model->state;
        if (count != 0) {
            model->state = (s16)(count - 1);
            pp_rotateuv((const f32 *)nat_obj_at(NAT_SID_AngleVec, nat_map_n64(model->data)), model->uv);
            count = model->state;
        }
        if (count == 0)
            effect_node_free(node, 1);
    }
}

PPRet pp_thunk_object_rotate_countdown_update(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    EffectNode *node = (EffectNode *)nat_obj_at(NAT_SID_EffectNode, a[0].v.i);

    if (node->link != NULL && nat_is_token(node->link))   /* an imported node: its link names the level object by address */
        node->link = nat_obj_at(NAT_SID_Target, nat_map_n64(node->link));
    pp_object_rotate_countdown_update(node, (s16)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_object_rotate_countdown_update = { "object_rotate_countdown_update", 0x8010E828u, "ii", 'v', 32, pp_thunk_object_rotate_countdown_update, 'g' };

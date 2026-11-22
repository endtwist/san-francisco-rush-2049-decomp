/*
 * track_prop_car_match_update — effect-node callback that hides a track prop while a player uses its car.
 *
 * With on == 0 the node is freed. Nothing happens while 0x801170FC is non-zero.
 * A prop already flagged 2 only spins: its velocity times the frame time
 * (0x8002EB94) rotates its matrix. Otherwise, when the prop's scene node is
 * flagged visible-capable (top bit of its flags), the prop type (+80) is mapped
 * to a car index (350, 351, 352, 355, 356, 357, 358, 360 become 0 to 7, anything
 * else -1). If any player's car index (+900) equals it the prop stays hidden;
 * otherwise the node is shown and the prop flagged 2. Props without the top
 * bit are hidden.
 *
 * ROM: 0x8010D680 (476 bytes)
 * Native: the node's link is the model record (TexAnimModel, made at its address: flag byte +4, scene-node handle, type halfword +80, UV matrix +20,
 * data word +108 = address of the velocity vector, AngleVec); the scene-node record is models[]. rotateuv is still a registry call that takes
 * the address of the scaled angles: they go through the frame slot of the unconverted port (16-byte frame, offset 0; audio/nat_frame.h).
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_args.h"
#include "native/nat_bounds.h"
#include "audio/nat_frame.h"
#include "rom_calls.h"
#undef effect_node_free
#undef scene_node_hide
#undef scene_node_show
void effect_node_free(EffectNode *node, s32 unlink);
void scene_node_hide(s32 node, s32 mode, u32 views);
void scene_node_show(s32 node, s32 mode, u32 views);

void pp_track_prop_car_match_update(EffectNode *node, s16 on);

void pp_track_prop_car_match_update(EffectNode *node, s16 on)
{
    TexAnimModel *t;
    s32 handle;
    s32 index;
    u32 flags;
    s32 i;

    if (on == 0) {
        effect_node_free(node, 1);
        return;
    }
    if (walk_disable != 0)
        return;
    t = (TexAnimModel *)nat_obj_at(NAT_SID_TexAnimModel, nat_map_n64(node->link));
    if (t->flags & 2) {
        const AngleVec *vel = (const AngleVec *)nat_obj_at(NAT_SID_AngleVec, nat_map_n64(t->data));
        u32 angles = nat_map_n64(NAT_FRAME_SLOT(16, 0));

        nat_st_f32(angles + 0, vel->v[0] * tick_dt);
        nat_st_f32(angles + 4, vel->v[1] * tick_dt);
        nat_st_f32(angles + 8, vel->v[2] * tick_dt);
        rotateuv(angles, nat_map_n64(&t->mat[0]));
        return;
    }
    handle = (s32)(((u32)(u16)t->handle_hi << 16) | (u16)t->id);
    flags = NAT_AT(models, (s16)handle).flags;
    if (flags & 2147483648u) {
        switch ((s32)t->cur) {
        case 350:
            index = 0;
            break;
        case 351:
            index = 1;
            break;
        case 352:
            index = 2;
            break;
        case 355:
            index = 3;
            break;
        case 356:
            index = 4;
            break;
        case 357:
            index = 5;
            break;
        case 358:
            index = 6;
            break;
        case 360:
            index = 7;
            break;
        default:
            index = -1;
            break;
        }
        if (index != -1) {
            for (i = 0; i < num_humans; i++) {
                if (index == NAT_AT(game_car, i).pl_weapon)
                    on = 0;
            }
            if (on) {
                scene_node_show(handle, 0, 15);
                t->flags = (u8)(t->flags | 2);
            }
        }
    } else {
        scene_node_hide(handle, 0, 15);
    }
}

PPRet pp_thunk_track_prop_car_match_update(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_track_prop_car_match_update((EffectNode *)nat_obj_at(NAT_SID_EffectNode, a[0].v.i), (s16)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_track_prop_car_match_update = { "track_prop_car_match_update", 0x8010D680u, "ii", 'v', 32, pp_thunk_track_prop_car_match_update, 'g' };

/*
 * target_pickup_collect — handles a car collecting a pickup target.
 *
 * Clears flag bit 4 of the target. If the car's state byte (0x80152B74 +
 * slot * 952) is non-negative and track_coin_collected accepts the pickup
 * number, it calls track_coin_mark_collected for the player, hides the target's two scene
 * nodes for that car, clears the car's bit in the missing mask (+72) and, when
 * the mask becomes 0, flags the target 0x80 (finished). It then plays the
 * pickup sound.
 *
 * ROM: 0x8010DF90 (364 bytes)
 * Native: Target and TargetData records (the coin data the target points to); the callees take the node and car numbers.
 */
#include "pp_rt.h"
#include "native/nat_idx.h"
#include "native/types.h"
#include "native/nat.h"
#include "rom_calls.h"
#undef scene_node_hide
#undef track_coin_collected
#undef track_coin_mark_collected
void scene_node_hide(s32 node, s32 mode, u32 views);
u32 track_coin_collected_of_player(s32 index, s32 bit);   /* track/track_coin_collected.c */
void pp_track_coin_mark_collected(s32 index, s32 bit);   /* math/track_coin_mark_collected.c */
s32 pp_car_sfx_play_at(s32 sound, s32 slot, const f32 *position, u8 mode);

void pp_target_pickup_collect(Target *t);

void pp_target_pickup_collect(Target *t)
{
    s8 slot = t->slot;
    TargetData *data;

    t->flags = (u8)(t->flags & 0xFB);
    data = t->data;
    if (game_car[nat_idx(slot, 6)].slot_35C >= 0 && track_coin_collected_of_player((s32)slot, (s32)data->coin) == 0) {
        s32 bit = 1 << (game_car[nat_idx(t->slot, 6)].slot_35C & 31);

        pp_track_coin_mark_collected((s32)t->slot, (s32)data->coin);
        scene_node_hide((u32)t->node, 1, (u32)bit);
        scene_node_hide((u32)data->handle, 1, (u32)bit);
        data->mask = (u16)(data->mask & ~bit);
        if (data->mask == 0)
            t->flags = (u8)(t->flags | 128);
        pp_car_sfx_play_at((u32)object_models[nat_idx(t->type, 131)].trackA, (s32)t->slot, t->soundPos, 2);
    }
}

PPRet pp_thunk_target_pickup_collect(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_target_pickup_collect((Target *)nat_obj_at(NAT_SID_Target, a[0].v.i));
    return r;
}
const PPPortInfo pp_info_target_pickup_collect = { "target_pickup_collect", 0x8010DF90u, "i", 'v', 32, pp_thunk_target_pickup_collect, 'g' };

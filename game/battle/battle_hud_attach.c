/*
 * battle_hud_attach — gives a player a HUD scene object (battle overlay, image B).
 *
 * Does nothing when the player's HUD handle is already set (not below 0). Otherwise the HUD draw record of the player's car data (its slot 20,
 * CarData + 0x2F0) is set up (state cleared, the draw callback word, the player id, the time word copied from timer_sec), a scene object is created for
 * it (scene_node_create_owned with the HUD texture id, 15, the car part slot's first id, 0x2000, the player, -1, 1) whose handle is kept in the
 * HUD record and in the car part slot (+0x18), and the object is offset by the HUD mount vector of the player's car type
 * (scene_node_pose_set). player is a halfword.
 *
 * ROM: 0x8038C910 (276 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "render/car_native.h"
#include "rom_calls.h"
#undef scene_node_create_owned
#undef scene_node_pose_set
s32 scene_node_create_owned(s32 id, s16 layer, s16 parent, s32 flags, s16 row, s16 col, s32 dynamic);
void scene_node_pose_set(s16 node, const f32 *pos, const f32 *mat);

void battle_hud_attach(s32 player);

void battle_hud_attach(s32 player)
{
    s32 p = (s16)player;
    CarSlot *hud = &car_slot_table(p)[20];
    CarPartSlot *slot = &NAT_AT(car_part_slots, p);
    s32 handle;

    if (hud->handle >= 0)
        return;
    hud->state = 0;
    hud->cb = 0x8038AA8Cu;
    hud->index = (s16)p;
    hud->time = timer_sec;
    handle = scene_node_create_owned(NAT_AT(texframes, 217).tex_id_0, 15, slot->id_0[0], 0x2000, p, -1, 1);
    slot->unk_18 = (u32)handle;
    hud->handle = (s16)handle;
    scene_node_pose_set(hud->handle, &NAT_AT(battle_mount[1].pos, NAT_AT(cars, p).car_type), 0);
}

PPRet pp_thunk_battle_hud_attach(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    battle_hud_attach((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_battle_hud_attach = { "battle_hud_attach", 0x8038C910u, "i", 'v', 32, pp_thunk_battle_hud_attach, 'h' };

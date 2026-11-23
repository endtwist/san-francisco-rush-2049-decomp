/*
 * coin_object_update — effect-node callback of a coin pickup.
 *
 * With update == 0 the node is freed. Nothing happens while the state word
 * 0x801170FC is non-zero. If the coin's entity is flagged 0x80 its scene nodes
 * and pool entry are freed. On the first run (flag bit 1 clear) the coin gets
 * a number (counter 0x80151610 plus 8 for the flag 64 kind, else counter
 * 0x80151964), a spin of 3 about y, a scene node at the entity position and
 * a colour, then for each player it asks track_coin_collected: players who
 * already have the coin get the node hidden for them, the others are noted in
 * the coin's missing mask (+72); when every player has it the coin is freed.
 * Every frame the spin rate scaled by the frame time rotates the coin matrix.
 * resource_set_object and resource_set_color are small helpers that write the
 * object and colour fields of a scene resource record (68 bytes at 0x8012E700).
 *
 * ROM: 0x8010E0FC (1000 bytes)  coin_object_update
 * ROM: none (C helper)  resource_set_object
 * ROM: none (C helper)  resource_set_color
 *
 * Native: the node is an EffectNode whose link is the coin's entity (a Target: flags, scene node, position) and whose data is the coin record
 * (TargetData: scene node of the coin model, matrix, position, spin, missing mask, number); the two helpers are the object and colour members of
 * the scene node (ModelRec.id, .v3C), the two colour words the rodata words at 0x80118E14 / 0x80118E18. The spin step is a local (the original's
 * frame at +0): under the harness the rotation is the registry call on the frame words, in the end state the direct call (nat_stage.h).
 */
#include "pp_rt.h"
#include "native/nat_idx.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_stage.h"
#include "rom_calls.h"
#undef scene_node_hide
void scene_node_hide(s32 node, s32 mode, u32 views);
s32 scene_node_create(s32 id, u32 object, s16 parent, s32 flags);
#undef scene_node_free
void scene_node_free(s16 index, s32 free_children, s32 free_siblings);
void effect_node_free(EffectNode *node, s32 unlink);
s32 pp_res_record_find_by_name(const u8 *name, s8 first, s8 last, s8 complain);
u32 track_coin_collected_of_player(s32 index, s32 bit);
#undef mat3_copy
void mat3_copy(const f32 *src, f32 *dst);

static const f32 identity[9] = { 1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f };   /* the 3x3 identity the ROM keeps at 0x8011418C */
#undef coin_object_update /* rom_calls.h: the registry call macro of this function */

void pp_coin_object_update(EffectNode *node, s16 update);
void pp_rotateuv(const f32 *angles, f32 *mat);

/* resource_set_object: the object field of a scene resource record */
static void resource_set_object(s16 index, s16 object)
{
    models[nat_idx(index, 600)].id = (u16)object;
}

/* resource_set_color: the colour word of a scene resource record */
static void resource_set_color(s16 index, u32 color)
{
    models[nat_idx(index, 600)].v3C = color;
}

/* the scene nodes and pool entry of a finished coin go, and its effect node */
static void coin_free(EffectNode *node, Target *entity, TargetData *coin)
{
    scene_node_free((s16)coin->handle, 0, 0);
    scene_node_free((s16)entity->node, 0, 0);
    pool_node_remove(nat_map_n64(&level_obj_pool), nat_map_n64(entity));
    effect_node_free(node, 1);
}

/* coin_object_update @ 0x8010E0FC */
void pp_coin_object_update(EffectNode *node, s16 update)
{
    Target *entity;
    TargetData *coin;
    u32 color_special;
    u32 color_normal;
    s32 number;
    s32 i;
    s32 alone;
    f32 rate[3];

    if (!update) {
        effect_node_free(node, 1);
        return;
    }
    if (walk_disable)
        return;
    entity = (Target *)nat_obj_at(NAT_SID_Target, nat_map_n64(node->link));
    coin = entity->data;
    if (entity->flags & 128) {
        coin_free(node, entity, coin);
        return;
    }
    if (!(entity->flags & 1)) {
        color_special = unk_80118E14;
        color_normal = unk_80118E18;
        if (entity->flags & 64) {
            number = coins.next_number_special + 8;
            coin->coin = (u16)number;
            coins.next_number_special = coins.next_number_special + 1;
        } else {
            number = coins.next_number;
            coin->coin = (u16)number;
            coins.next_number = coins.next_number + 1;
        }
        resource_set_object((s16)entity->node,
                            (s16)pp_res_record_find_by_name(unk_80121DB0.unk_0, 0, (s8)(lang.unk_0_0 - 1), 1));
        coin->spin[0] = 0.0f;
        coin->spin[2] = 0.0f;
        coin->spin[1] = 3.0f;
        mat3_copy(identity, coin->matrix);
        coin->position[0] = entity->soundPos[0];
        coin->position[1] = entity->soundPos[1];
        coin->position[2] = entity->soundPos[2];
        if (entity->flags & 64) {
            coin->handle = scene_node_create(pp_res_record_find_by_name(&unk_80121DB0.unk_0[12], 0, (s8)(lang.unk_0_0 - 1), 1), nat_map_n64(coin->matrix), (s16)-1, 262144);
            resource_set_color((s16)entity->node, color_special);
        } else {
            coin->handle = scene_node_create(pp_res_record_find_by_name(unk_80121DB0.unk_1C, 0, (s8)(lang.unk_0_0 - 1), 1), nat_map_n64(coin->matrix), (s16)-1, 262144);
            resource_set_color((s16)entity->node, color_normal);
        }
        coin->mask = 0;
        alone = 1;
        for (i = 0; i < num_humans; i++) {
            if (!track_coin_collected_of_player(i, number)) {
                alone = 0;
                coin->mask = (u16)(coin->mask | (1 << (i & 31)));
            } else {
                s32 bit = 1 << (game_car[nat_idx(i, 6)].slot_35C & 31);

                scene_node_hide((u32)entity->node, 1, (u32)bit);
                scene_node_hide((u32)coin->handle, 1, (u32)bit);
            }
        }
        if (alone) {
            coin_free(node, entity, coin);
            return;
        }
        entity->flags = (u8)(entity->flags | 1);
    }
    rate[0] = coin->spin[0] * tick_dt;
    rate[1] = coin->spin[1] * tick_dt;
    rate[2] = coin->spin[2] * tick_dt;
    (pp_rotateuv)(rate, coin->matrix);
}

PPRet pp_thunk_coin_object_update(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_coin_object_update((EffectNode *)nat_ptr(a[0].v.i), (s16)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_coin_object_update = { "coin_object_update", 0x8010E0FCu, "ii", 'v', 32, pp_thunk_coin_object_update, 'g' };

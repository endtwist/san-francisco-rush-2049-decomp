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
 */
#include "pp_rt.h"

static void pp_resource_set_object(s16 index, s16 object);
static void pp_resource_set_color(s16 index, u32 color);
void pp_coin_object_update(u32 node, s16 update);

static /* resource_set_object @ 0x00000000 */
void pp_resource_set_object(s16 index, s16 object)
{
    {
        pp_st_s16(0x8012E700u + (u32)index * 68u + 20 /*Resource.object*/, object);
    }
}

static /* resource_set_color @ 0x00000000 */
void pp_resource_set_color(s16 index, u32 color)
{
    {
        pp_st_u32(0x8012E700u + (u32)index * 68u + 60 /*Resource.color*/, pp_ld_u32(color));
    }
}

/* coin_object_update @ 0x8010E0FC */
void pp_coin_object_update(u32 node, s16 update)
{
    PP_FRAME(_fp, 136);
    {
        u32 entity;
        u32 coin;
        s32 number;
        s32 i;
        s32 alone;
        u32 player;
        u32 rate;
        if (!update)
            {
                pp_call_v(0x8009079Cu, "ii", "effect_node_free", 2, pp_ai(node), pp_ai(1));
                return;
            }
        if (pp_ld_s32(0x801170FCu))
            return;
        entity = pp_ld_u32(node + 12 /*Node.entity*/);
        coin = pp_ld_u32(entity + 108 /*Entity.coin*/);
        if (pp_ld_u8(entity + 4 /*Entity.flags*/) & 128)
            {
                pp_call_v(0x80090088u, "iii", "scene_node_free", 3, pp_ai((u32)pp_ld_s16(coin + 2 /*EntityHdr.handle*/)), pp_ai(0), pp_ai(0));
                pp_call_v(0x80090088u, "iii", "scene_node_free", 3, pp_ai((u32)pp_ld_s16(entity + 12 /*Entity.id*/ + 0 /*Id.part*/ + 2 /*.index*/)), pp_ai(0), pp_ai(0));
                pp_call_v(0x800AFA84u, "ii", "pool_node_remove", 2, pp_ai(0x80143FC8u), pp_ai(entity));
                pp_call_v(0x8009079Cu, "ii", "effect_node_free", 2, pp_ai(node), pp_ai(1));
                return;
            }
        if (!(pp_ld_u8(entity + 4 /*Entity.flags*/) & 1))
            {
                pp_st_u32(_fp + 12 + 0 * 4u, pp_ld_u32(0x80118E14u));
                pp_st_u32(_fp + 16 + 0 * 4u, pp_ld_u32(0x80118E18u));
                if (pp_ld_u8(entity + 4 /*Entity.flags*/) & 64)
                    {
                        number = pp_ld_s32(0x80151610u) + 8;
                        pp_st_s16(coin + 74 /*Coin.number*/, (s16)number);
                        pp_st_s32(0x80151610u, pp_ld_s32(0x80151610u) + 1);
                    }
                else
                    {
                        number = pp_ld_s32(0x80151964u);
                        pp_st_s16(coin + 74 /*Coin.number*/, (s16)number);
                        pp_st_s32(0x80151964u, pp_ld_s32(0x80151964u) + 1);
                    }
                pp_resource_set_object(pp_ld_s16(entity + 12 /*Entity.id*/ + 0 /*Id.part*/ + 2 /*.index*/), (s16)(s32)pp_call_i(0x80092E2Cu, "iiii", "res_record_find_by_name", 4, pp_ai(0x80121DB0u), pp_ai(0), pp_ai((u32)(s8)(pp_ld_u8(0x80140BDCu) - 1)), pp_ai(1)));
                pp_st_f32(coin + 60 /*Coin.spin*/ + 0 * 4u, 0.0f);
                pp_st_f32(coin + 60 /*Coin.spin*/ + 2 * 4u, 0.0f);
                pp_st_f32(coin + 60 /*Coin.spin*/ + 1 * 4u, 3.0f);
                pp_call_v(0x8008D6B0u, "ii", "mat3_copy", 2, pp_ai(0x8011418Cu), pp_ai(coin + 4 /*Coin.matrix*/));
                pp_st_f32(coin + 40 /*Coin.position*/ + 0 * 4u, pp_ld_f32(entity + 56 /*Entity.position*/ + 0 * 4u));
                pp_st_f32(coin + 40 /*Coin.position*/ + 1 * 4u, pp_ld_f32(entity + 56 /*Entity.position*/ + 1 * 4u));
                pp_st_f32(coin + 40 /*Coin.position*/ + 2 * 4u, pp_ld_f32(entity + 56 /*Entity.position*/ + 2 * 4u));
                if (pp_ld_u8(entity + 4 /*Entity.flags*/) & 64)
                    {
                        pp_st_s32(coin + 0 /*Coin.model*/, (s32)pp_call_i(0x8008E26Cu, "iiii", "scene_node_create", 4, pp_ai((u32)(s32)pp_call_i(0x80092E2Cu, "iiii", "res_record_find_by_name", 4, pp_ai(0x80121DBCu), pp_ai(0), pp_ai((u32)(s8)(pp_ld_u8(0x80140BDCu) - 1)), pp_ai(1))), pp_ai(coin + 4 /*Coin.matrix*/), pp_ai((u32)(s16)-1), pp_ai(262144)));
                        pp_resource_set_color(pp_ld_s16(entity + 12 /*Entity.id*/ + 0 /*Id.part*/ + 2 /*.index*/), _fp + 12);
                    }
                else
                    {
                        pp_st_s32(coin + 0 /*Coin.model*/, (s32)pp_call_i(0x8008E26Cu, "iiii", "scene_node_create", 4, pp_ai((u32)(s32)pp_call_i(0x80092E2Cu, "iiii", "res_record_find_by_name", 4, pp_ai(0x80121DCCu), pp_ai(0), pp_ai((u32)(s8)(pp_ld_u8(0x80140BDCu) - 1)), pp_ai(1))), pp_ai(coin + 4 /*Coin.matrix*/), pp_ai((u32)(s16)-1), pp_ai(262144)));
                        pp_resource_set_color(pp_ld_s16(entity + 12 /*Entity.id*/ + 0 /*Id.part*/ + 2 /*.index*/), _fp + 16);
                    }
                pp_st_u16(coin + 72 /*Coin.missing*/, 0);
                alone = 1;
                for (i = 0; i < pp_ld_s16(0x8014A108u); i++)
                    {
                        if (!pp_call_i(0x800F7A98u, "ii", "track_coin_collected", 2, pp_ai((u32)i), pp_ai((u32)number)))
                            {
                                alone = 0;
                                pp_st_u16(coin + 72 /*Coin.missing*/, (u16)(pp_ld_u16(coin + 72 /*Coin.missing*/) | (1 << (i & 31))));
                            }
                        else
                            {
                                player = 0x80152818u + (u32)i * 952u;
                                pp_call_v(0x8008AE8Cu, "iii", "scene_node_hide", 3, pp_ai((u32)pp_ld_s32(entity + 12 /*Entity.id*/ + 0 /*Id.handle*/)), pp_ai(1), pp_ai((u32)(1 << (pp_ld_s8(player + 860 /*Player.slot*/) & 31))));
                                pp_call_v(0x8008AE8Cu, "iii", "scene_node_hide", 3, pp_ai((u32)pp_ld_s32(coin + 0 /*Coin.model*/)), pp_ai(1), pp_ai((u32)(1 << (pp_ld_s8(player + 860 /*Player.slot*/) & 31))));
                            }
                    }
                if (alone)
                    {
                        pp_call_v(0x80090088u, "iii", "scene_node_free", 3, pp_ai((u32)pp_ld_s16(coin + 2 /*EntityHdr.handle*/)), pp_ai(0), pp_ai(0));
                        pp_call_v(0x80090088u, "iii", "scene_node_free", 3, pp_ai((u32)pp_ld_s16(entity + 12 /*Entity.id*/ + 0 /*Id.part*/ + 2 /*.index*/)), pp_ai(0), pp_ai(0));
                        pp_call_v(0x800AFA84u, "ii", "pool_node_remove", 2, pp_ai(0x80143FC8u), pp_ai(entity));
                        pp_call_v(0x8009079Cu, "ii", "effect_node_free", 2, pp_ai(node), pp_ai(1));
                        return;
                    }
                pp_st_u8(entity + 4 /*Entity.flags*/, (u8)(pp_ld_u8(entity + 4 /*Entity.flags*/) | 1));
            }
        rate = pp_ld_u32(entity + 108 /*Entity.coin*/) + 60 /*Coin.spin*/;
        pp_st_f32(_fp + 0 + 0 * 4u, pp_ld_f32(rate + 0 * 4u) * pp_ld_f32(0x8002EB94u));
        pp_st_f32(_fp + 0 + 1 * 4u, pp_ld_f32(rate + 1 * 4u) * pp_ld_f32(0x8002EB94u));
        pp_st_f32(_fp + 0 + 2 * 4u, pp_ld_f32(rate + 2 * 4u) * pp_ld_f32(0x8002EB94u));
        pp_call_v(0x800D03DCu, "ii", "rotateuv", 2, pp_ai(_fp + 0), pp_ai(coin + 4 /*Coin.matrix*/));
        if (entity)
            {
            }
    }
}

PPRet pp_thunk_coin_object_update(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_coin_object_update(a[0].v.i, (s16)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_coin_object_update = { "coin_object_update", 0x8010E0FCu, "ii", 'v', 32, pp_thunk_coin_object_update, 'g' };

/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_8010E0FC
 *   ROM addr : 0x8010E0FC   size: 1000 bytes   image: game (0x80086A50)
 *   subsystem: ai
 *   source   : SFRush2049-decomp/src/blob/func_8010E0FC.c (byte-matched; lock src/blob/func_8010E0FC.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_8010E0FC.c (see docs/058). */
#include "pp_rt.h"

static void pp_resource_set_object(s16 index, s16 object);
static void pp_resource_set_color(s16 index, u32 color);
void pp_func_8010E0FC(u32 node, s16 update);

static /* resource_set_object @ 0x00000000: mechanically ported by port.py */
void pp_resource_set_object(s16 index, s16 object)
{
    {
        pp_st_s16(((0x8012E700u + (u32)(index) * 68u) + 20 /*Resource.object*/), object);
    }
}

static /* resource_set_color @ 0x00000000: mechanically ported by port.py */
void pp_resource_set_color(s16 index, u32 color)
{
    {
        pp_st_u32(((0x8012E700u + (u32)(index) * 68u) + 60 /*Resource.color*/), pp_ld_u32(color));
    }
}

/* func_8010E0FC @ 0x8010E0FC: mechanically ported by port.py */
void pp_func_8010E0FC(u32 node, s16 update)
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
        if ((!update))
            {
                pp_call_v(0x8009079Cu, "ii", "entity_transform_apply", 2, pp_ai((u32)(node)), pp_ai((u32)(1)));
                return;
            }
        if (pp_ld_s32(0x801170FCu))
            return;
        (entity = (u32)(pp_ld_u32((node + 12 /*Node.entity*/))));
        (coin = (u32)(pp_ld_u32((entity + 108 /*Entity.coin*/))));
        if ((((s32)(pp_ld_u8((entity + 4 /*Entity.flags*/)))) & 128))
            {
                pp_call_v(0x80090088u, "iii", "entity_spawn_callback", 3, pp_ai((u32)(pp_ld_s16(((((u32)(coin))) + 2 /*EntityHdr.handle*/)))), pp_ai((u32)(0)), pp_ai((u32)(0)));
                pp_call_v(0x80090088u, "iii", "entity_spawn_callback", 3, pp_ai((u32)(pp_ld_s16((((entity + 12 /*Entity.id*/) + 0 /*Id.part*/) + 2 /*.index*/)))), pp_ai((u32)(0)), pp_ai((u32)(0)));
                pp_call_v(0x800AFA84u, "ii", "func_800AFA84", 2, pp_ai((u32)(((u32)(0x80143FC8u)))), pp_ai((u32)(((u32)(entity)))));
                pp_call_v(0x8009079Cu, "ii", "entity_transform_apply", 2, pp_ai((u32)(node)), pp_ai((u32)(1)));
                return;
            }
        if ((!((((s32)(pp_ld_u8((entity + 4 /*Entity.flags*/)))) & 1))))
            {
                pp_st_u32(((_fp + 12) + (u32)(0) * 4u), pp_ld_u32(0x80118E14u));
                pp_st_u32(((_fp + 16) + (u32)(0) * 4u), pp_ld_u32(0x80118E18u));
                if ((((s32)(pp_ld_u8((entity + 4 /*Entity.flags*/)))) & 64))
                    {
                        (number = (s32)((pp_ld_s32(0x80151610u) + 8)));
                        pp_st_s16((coin + 74 /*Coin.number*/), ((s16)(number)));
                        ({ u32 _t1 = 0x80151610u; s32 _o = pp_ld_s32(_t1); s32 _n = (s32)(_o + 1); pp_st_s32(_t1, _n); _o; });
                    }
                else
                    {
                        (number = (s32)(pp_ld_s32(0x80151964u)));
                        pp_st_s16((coin + 74 /*Coin.number*/), ((s16)(number)));
                        ({ u32 _t2 = 0x80151964u; s32 _o = pp_ld_s32(_t2); s32 _n = (s32)(_o + 1); pp_st_s32(_t2, _n); _o; });
                    }
                pp_resource_set_object(pp_ld_s16((((entity + 12 /*Entity.id*/) + 0 /*Id.part*/) + 2 /*.index*/)), ((s16)(((s32)pp_call_i(0x80092E2Cu, "iiii", "string_copy_format", 4, pp_ai((u32)(0x80121DB0u)), pp_ai((u32)(((s8)(0)))), pp_ai((u32)(((s8)((((s32)(pp_ld_u8(0x80140BDCu))) - 1))))), pp_ai((u32)(((s8)(1)))))))));
                pp_st_f32(((coin + 60 /*Coin.spin*/) + (u32)(0) * 4u), 0x0.0p+0f);
                pp_st_f32(((coin + 60 /*Coin.spin*/) + (u32)(2) * 4u), 0x0.0p+0f);
                pp_st_f32(((coin + 60 /*Coin.spin*/) + (u32)(1) * 4u), 0x1.8000000000000p+1f);
                pp_call_v(0x8008D6B0u, "ii", "math_utility", 2, pp_ai((u32)(((u32)(0x8011418Cu)))), pp_ai((u32)(((u32)((coin + 4 /*Coin.matrix*/))))));
                pp_st_f32(((coin + 40 /*Coin.position*/) + (u32)(0) * 4u), pp_ld_f32(((entity + 56 /*Entity.position*/) + (u32)(0) * 4u)));
                pp_st_f32(((coin + 40 /*Coin.position*/) + (u32)(1) * 4u), pp_ld_f32(((entity + 56 /*Entity.position*/) + (u32)(1) * 4u)));
                pp_st_f32(((coin + 40 /*Coin.position*/) + (u32)(2) * 4u), pp_ld_f32(((entity + 56 /*Entity.position*/) + (u32)(2) * 4u)));
                if ((((s32)(pp_ld_u8((entity + 4 /*Entity.flags*/)))) & 64))
                    {
                        pp_st_s32((coin + 0 /*Coin.model*/), ((s32)pp_call_i(0x8008E26Cu, "iiii", "func_8008E26C", 4, pp_ai((u32)(((s32)pp_call_i(0x80092E2Cu, "iiii", "string_copy_format", 4, pp_ai((u32)(0x80121DBCu)), pp_ai((u32)(((s8)(0)))), pp_ai((u32)(((s8)((((s32)(pp_ld_u8(0x80140BDCu))) - 1))))), pp_ai((u32)(((s8)(1)))))))), pp_ai((u32)(((u32)((coin + 4 /*Coin.matrix*/))))), pp_ai((u32)(((s16)((-1))))), pp_ai((u32)(262144)))));
                        pp_resource_set_color(pp_ld_s16((((entity + 12 /*Entity.id*/) + 0 /*Id.part*/) + 2 /*.index*/)), (_fp + 12));
                    }
                else
                    {
                        pp_st_s32((coin + 0 /*Coin.model*/), ((s32)pp_call_i(0x8008E26Cu, "iiii", "func_8008E26C", 4, pp_ai((u32)(((s32)pp_call_i(0x80092E2Cu, "iiii", "string_copy_format", 4, pp_ai((u32)(0x80121DCCu)), pp_ai((u32)(((s8)(0)))), pp_ai((u32)(((s8)((((s32)(pp_ld_u8(0x80140BDCu))) - 1))))), pp_ai((u32)(((s8)(1)))))))), pp_ai((u32)(((u32)((coin + 4 /*Coin.matrix*/))))), pp_ai((u32)(((s16)((-1))))), pp_ai((u32)(262144)))));
                        pp_resource_set_color(pp_ld_s16((((entity + 12 /*Entity.id*/) + 0 /*Id.part*/) + 2 /*.index*/)), (_fp + 16));
                    }
                pp_st_u16((coin + 72 /*Coin.missing*/), ((u16)(0)));
                (alone = (s32)(1));
                for ((i = (s32)(0)); (i < ((s32)(pp_ld_s16(0x8014A108u)))); (i++))
                    {
                        if ((!pp_call_i(0x800F7A98u, "ii", "func_800F7A98", 2, pp_ai((u32)(i)), pp_ai((u32)(number)))))
                            {
                                (alone = (s32)(0));
                                ({ u32 _t3 = (coin + 72 /*Coin.missing*/); pp_st_u16(_t3, (u16)((s32)pp_ld_u16(_t3) | (s32)((1 << ((i) & 31))))); });
                            }
                        else
                            {
                                (player = (u32)((0x80152818u + (u32)(i) * 952u)));
                                pp_call_v(0x8008AE8Cu, "iii", "model_data_load", 3, pp_ai((u32)(pp_ld_s32(((entity + 12 /*Entity.id*/) + 0 /*Id.handle*/)))), pp_ai((u32)(1)), pp_ai((u32)(((u32)((1 << ((((s32)(pp_ld_s8((player + 860 /*Player.slot*/))))) & 31)))))));
                                pp_call_v(0x8008AE8Cu, "iii", "model_data_load", 3, pp_ai((u32)(pp_ld_s32((coin + 0 /*Coin.model*/)))), pp_ai((u32)(1)), pp_ai((u32)(((u32)((1 << ((((s32)(pp_ld_s8((player + 860 /*Player.slot*/))))) & 31)))))));
                            }
                    }
                if (alone)
                    {
                        pp_call_v(0x80090088u, "iii", "entity_spawn_callback", 3, pp_ai((u32)(pp_ld_s16(((((u32)(coin))) + 2 /*EntityHdr.handle*/)))), pp_ai((u32)(0)), pp_ai((u32)(0)));
                        pp_call_v(0x80090088u, "iii", "entity_spawn_callback", 3, pp_ai((u32)(pp_ld_s16((((entity + 12 /*Entity.id*/) + 0 /*Id.part*/) + 2 /*.index*/)))), pp_ai((u32)(0)), pp_ai((u32)(0)));
                        pp_call_v(0x800AFA84u, "ii", "func_800AFA84", 2, pp_ai((u32)(((u32)(0x80143FC8u)))), pp_ai((u32)(((u32)(entity)))));
                        pp_call_v(0x8009079Cu, "ii", "entity_transform_apply", 2, pp_ai((u32)(node)), pp_ai((u32)(1)));
                        return;
                    }
                ({ u32 _t4 = (entity + 4 /*Entity.flags*/); pp_st_u8(_t4, (u8)((s32)pp_ld_u8(_t4) | (s32)(1))); });
            }
        (rate = (u32)((pp_ld_u32((entity + 108 /*Entity.coin*/)) + 60 /*Coin.spin*/)));
        pp_st_f32(((_fp + 0) + (u32)(0) * 4u), (pp_ld_f32((rate + (u32)(0) * 4u)) * pp_ld_f32(0x8002EB94u)));
        pp_st_f32(((_fp + 0) + (u32)(1) * 4u), (pp_ld_f32((rate + (u32)(1) * 4u)) * pp_ld_f32(0x8002EB94u)));
        pp_st_f32(((_fp + 0) + (u32)(2) * 4u), (pp_ld_f32((rate + (u32)(2) * 4u)) * pp_ld_f32(0x8002EB94u)));
        pp_call_v(0x800D03DCu, "ii", "sound_position_set", 2, pp_ai((u32)(((u32)((_fp + 0))))), pp_ai((u32)(((u32)((coin + 4 /*Coin.matrix*/))))));
        if (entity)
            {
            }
    }
}

PPRet pp_thunk_func_8010E0FC(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_8010E0FC((u32)a[0].v.i, (s16)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_func_8010E0FC = { "func_8010E0FC", 0x8010E0FCu, "ii", 'v', 32, pp_thunk_func_8010E0FC, 'g' };

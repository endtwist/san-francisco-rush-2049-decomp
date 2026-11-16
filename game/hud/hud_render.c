/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : hud_render
 *   ROM addr : 0x800CADA4   size: 2420 bytes   image: game (0x80086A50)
 *   subsystem: hud
 *   source   : SFRush2049-decomp/src/blob/hud_render.c (byte-matched; lock src/blob/hud_render.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/hud_render.c (see docs/058). */
#include "pp_rt.h"

static s32 pp_func_8008B2B4(void);
static f32 pp_func_8008B2E4(f32 max);
static void pp_resource_set_frame(s16 index, u16 frame);
static void pp_vadd(u32 a, u32 b, u32 out);
void pp_hud_render(void);

static /* func_8008B2B4 @ 0x8008B2B4: mechanically ported by port.py */
s32 pp_func_8008B2B4(void)
{
    {
        pp_st_s32(0x8011735Cu, ((pp_ld_s32(0x8011735Cu) * 1103515245) + 12345));
        return (((pp_ld_s32(0x8011735Cu) >> 16)) & 32767);
    }
}

static /* func_8008B2E4 @ 0x8008B2E4: mechanically ported by port.py */
f32 pp_func_8008B2E4(f32 max)
{
    {
        f32 rannum;
        (rannum = (f32)((((((f32)(((pp_func_8008B2B4() & 32767)))) * max)) / 0x1.0000000000000p+15f)));
        return rannum;
    }
}

static /* resource_set_frame @ 0x00000000: mechanically ported by port.py */
void pp_resource_set_frame(s16 index, u16 frame)
{
    {
        pp_st_s16(((0x8012E700u + (u32)(index) * 68u) + 20 /*Resource.frame*/), ((s16)(frame)));
    }
}

static /* vadd @ 0x00000000: mechanically ported by port.py */
void pp_vadd(u32 a, u32 b, u32 out)
{
    {
        pp_st_f32((out + (u32)(0) * 4u), (pp_ld_f32((a + (u32)(0) * 4u)) + pp_ld_f32((b + (u32)(0) * 4u))));
        pp_st_f32((out + (u32)(1) * 4u), (pp_ld_f32((a + (u32)(1) * 4u)) + pp_ld_f32((b + (u32)(1) * 4u))));
        pp_st_f32((out + (u32)(2) * 4u), (pp_ld_f32((a + (u32)(2) * 4u)) + pp_ld_f32((b + (u32)(2) * 4u))));
    }
}

/* hud_render @ 0x800CADA4: mechanically ported by port.py */
void pp_hud_render(void)
{
    PP_FRAME(_fp, 88);
    {
        u32 puff;
        s16 car;
        s16 type;
        s16 speed;
        s16 aspeed;
        f32 scale;
        s32 i;
        s32 j;
        u32 player;
        u32 next;
        for ((puff = (u32)(pp_ld_u32(0x8013F1F0u))); (puff != ((u32)(0))); (puff = (u32)(next)))
            {
                (next = (u32)(pp_ld_u32((puff + 0 /*Puff.next*/))));
                (car = (s16)(pp_ld_s16((puff + 84 /*Puff.car*/))));
                (type = (s16)(((s16)((((pp_ld_u32((puff + 80 /*Puff.flags*/)) >> 17)) & ((u32)(15)))))));
                if ((pp_ld_u32((puff + 80 /*Puff.flags*/)) & ((u32)(16))))
                    {
                        (player = (u32)(((u32)(((u32)((0x80152818u + (u32)(car) * 952u)))))));
                        (speed = (s16)(((s16)((((s32)(pp_ld_s16((player + 248 /*Player.speed*/)))) >> 2)))));
                        (aspeed = (s16)(pp_f2i_s16(fabsf(((f32)(speed))))));
                        if ((((s32)(pp_ld_s8((player + 861 /*Player.view*/)))) < 2))
                            {
                                pp_call_v(0x8008AE8Cu, "iii", "model_data_load", 3, pp_ai((u32)(pp_ld_s32(((puff + 52 /*Puff.id*/) + 0 /*Id.handle*/)))), pp_ai((u32)(1)), pp_ai((u32)(((u32)((1 << ((((s32)(pp_ld_s8((player + 860 /*Player.slot*/))))) & 31)))))));
                            }
                        else
                            {
                                pp_call_v(0x8008B0D8u, "iii", "model_transform_setup", 3, pp_ai((u32)(pp_ld_s32(((puff + 52 /*Puff.id*/) + 0 /*Id.handle*/)))), pp_ai((u32)(0)), pp_ai((u32)(((u32)((1 << ((((s32)(pp_ld_s8((player + 860 /*Player.slot*/))))) & 31)))))));
                            }
                        if (((((s32)(pp_ld_u16((((0x8014A250u + (u32)(car) * 2056u) + 1564 /*Car.exhaust*/) + (u32)(type) * 2u)))) != 2) || (((s32)(aspeed)) < 10)))
                            {
                                switch (((s32)(type)))
                                    {
                                        case 0:
                                            ({ u32 _t1 = (0x801392D8u + (u32)(car) * 4u); pp_st_u32(_t1, (u32)((u32)pp_ld_u32(_t1) & (u32)(((u32)((~256)))))); });
                                        break;
                                        case 1:
                                            ({ u32 _t2 = (0x801392D8u + (u32)(car) * 4u); pp_st_u32(_t2, (u32)((u32)pp_ld_u32(_t2) & (u32)(((u32)((~512)))))); });
                                        break;
                                        case 2:
                                            ({ u32 _t3 = (0x801392D8u + (u32)(car) * 4u); pp_st_u32(_t3, (u32)((u32)pp_ld_u32(_t3) & (u32)(((u32)((~1024)))))); });
                                        break;
                                        case 3:
                                            ({ u32 _t4 = (0x801392D8u + (u32)(car) * 4u); pp_st_u32(_t4, (u32)((u32)pp_ld_u32(_t4) & (u32)(((u32)((~2048)))))); });
                                        break;
                                    }
                                goto kill;
                            }
                        pp_st_f32(((_fp + 12) + (u32)(0) * 4u), pp_ld_f32(((player + 20 /*Player.direction*/) + (u32)(0) * 4u)));
                        pp_st_f32(((_fp + 12) + (u32)(1) * 4u), pp_ld_f32(((player + 20 /*Player.direction*/) + (u32)(1) * 4u)));
                        pp_st_f32(((_fp + 12) + (u32)(2) * 4u), pp_ld_f32(((player + 20 /*Player.direction*/) + (u32)(2) * 4u)));
                        pp_call_f(0x8008E0B8u, "i", "func_8008E0B8", 1, pp_ai((u32)((_fp + 12))));
                        pp_call_v(0x8008B4C4u, "ii", "vector_normalize_length", 2, pp_ai((u32)((_fp + 12))), pp_ai((u32)((_fp + 52))));
                        pp_call_v(0x8008D6B0u, "ii", "math_utility", 2, pp_ai((u32)(((u32)((_fp + 52))))), pp_ai((u32)(((u32)((puff + 4 /*Puff.matrix*/))))));
                        if ((((s32)(aspeed)) < 90))
                            {
                                if ((((s32)(speed)) < 0))
                                    {
                                        (scale = (f32)((((((f32)(((s32)(aspeed)))) / 0x1.1800000000000p+6f) * 0x1.8000000000000p-1f) + 0x1.0000000000000p-2f)));
                                    }
                                else
                                    {
                                        (scale = (f32)((((((f32)(((s32)(aspeed)))) / 0x1.6800000000000p+6f) * 0x1.b333340000000p-1f) + 0x1.3333340000000p-3f)));
                                    }
                                for ((i = (s32)(0)); (i < 3); (i++))
                                    {
                                        for ((j = (s32)(0)); (j < 3); (j++))
                                            {
                                                ({ u32 _t5 = (((puff + 4 /*Puff.matrix*/) + (u32)(i) * 12u) + (u32)(j) * 4u); pp_st_f32(_t5, (f32)((f32)pp_ld_f32(_t5) * (f32)(scale))); });
                                            }
                                    }
                            }
                        pp_st_f32(((puff + 40 /*Puff.position*/) + (u32)(0) * 4u), pp_ld_f32((((player + 116 /*Player.exhaust*/) + (u32)(type) * 12u) + (u32)(0) * 4u)));
                        pp_st_f32(((puff + 40 /*Puff.position*/) + (u32)(1) * 4u), pp_ld_f32((((player + 116 /*Player.exhaust*/) + (u32)(type) * 12u) + (u32)(1) * 4u)));
                        pp_st_f32(((puff + 40 /*Puff.position*/) + (u32)(2) * 4u), pp_ld_f32((((player + 116 /*Player.exhaust*/) + (u32)(type) * 12u) + (u32)(2) * 4u)));
                        pp_vadd((puff + 40 /*Puff.position*/), (puff + 68 /*Puff.velocity*/), (puff + 40 /*Puff.position*/));
                        ({ u32 _t6 = ((puff + 40 /*Puff.position*/) + (u32)(1) * 4u); pp_st_f32(_t6, (f32)((f32)pp_ld_f32(_t6) + (f32)(0x1.4000000000000p+0f))); });
                        ({ u32 _t7 = (puff + 64 /*Puff.timer*/); pp_st_f32(_t7, (f32)((f32)pp_ld_f32(_t7) - (f32)(pp_ld_f32(0x8002EB94u)))); });
                        if ((pp_ld_f32((puff + 64 /*Puff.timer*/)) <= 0x0.0p+0f))
                            {
                                pp_resource_set_frame(pp_ld_s16((((puff + 52 /*Puff.id*/) + 0 /*Id.part*/) + 2 /*.index*/)), pp_ld_u16(((0x80142948u + (u32)(1) * 18u) + (u32)(pp_ld_s16((puff + 86 /*Puff.frame*/))) * 2u)));
                                ({ u32 _t8 = (puff + 86 /*Puff.frame*/); s16 _o = pp_ld_s16(_t8); s16 _n = (s16)(_o + 1); pp_st_s16(_t8, _n); _o; });
                                if ((((s32)(pp_ld_s16((puff + 86 /*Puff.frame*/)))) >= 8))
                                    {
                                        pp_st_s16((puff + 86 /*Puff.frame*/), ((s16)(0)));
                                    }
                                pp_st_f32((puff + 64 /*Puff.timer*/), 0x1.1111000000000p-5f);
                            }
                    }
                else
                    if ((((s32)(type)) == 5))
                        {
                            do
                                {
                                    if ((!pp_ld_s8(((0x8014A250u + (u32)(car) * 2056u) + 1600 /*Car.enabled*/))))
                                        {
                                            goto kill;
                                        }
                                    if ((((s32)(pp_ld_s16((puff + 86 /*Puff.frame*/)))) == (-1)))
                                        {
                                            if ((pp_ld_f32(((0x8012E700u + (u32)(pp_ld_s32(((puff + 52 /*Puff.id*/) + 0 /*Id.handle*/))) * 68u) + 12 /*Resource.scale*/)) < pp_ld_f32((puff + 60 /*Puff.life*/))))
                                                {
                                                    ({ u32 _t9 = ((0x8012E700u + (u32)(pp_ld_s32(((puff + 52 /*Puff.id*/) + 0 /*Id.handle*/))) * 68u) + 12 /*Resource.scale*/); pp_st_f32(_t9, (f32)((f32)pp_ld_f32(_t9) + (f32)(0x1.47ae140000000p-5f))); });
                                                }
                                            else
                                                {
                                                    pp_st_s16((puff + 86 /*Puff.frame*/), ((s16)(0)));
                                                }
                                        }
                                    else
                                        {
                                            if ((((s32)(pp_ld_s16((puff + 86 /*Puff.frame*/)))) < 8))
                                                {
                                                    ({ u32 _t10 = ((0x8012E700u + (u32)(pp_ld_s32(((puff + 52 /*Puff.id*/) + 0 /*Id.handle*/))) * 68u) + 12 /*Resource.scale*/); pp_st_f32(_t10, (f32)((f32)pp_ld_f32(_t10) - (f32)(0x1.eb851e0000000p-6f))); });
                                                }
                                            else
                                                {
                                                    ({ u32 _t11 = ((0x8012E700u + (u32)(pp_ld_s32(((puff + 52 /*Puff.id*/) + 0 /*Id.handle*/))) * 68u) + 12 /*Resource.scale*/); pp_st_f32(_t11, (f32)((f32)pp_ld_f32(_t11) + (f32)(0x1.eb851e0000000p-6f))); });
                                                }
                                            if ((((s32)(pp_ld_s16((puff + 86 /*Puff.frame*/)))) >= 14))
                                                {
                                                    pp_st_s16((puff + 86 /*Puff.frame*/), ((s16)(0)));
                                                }
                                            else
                                                {
                                                    ({ u32 _t12 = (puff + 86 /*Puff.frame*/); s16 _o = pp_ld_s16(_t12); s16 _n = (s16)(_o + 1); pp_st_s16(_t12, _n); _o; });
                                                }
                                        }
                                    (player = (u32)(((u32)(((u32)((0x80152818u + (u32)(car) * 952u)))))));
                                    pp_st_f32(((_fp + 0) + (u32)(0) * 4u), pp_ld_f32(((player + 8 /*Player.position*/) + (u32)(0) * 4u)));
                                    pp_st_f32(((_fp + 0) + (u32)(1) * 4u), pp_ld_f32(((player + 8 /*Player.position*/) + (u32)(1) * 4u)));
                                    pp_st_f32(((_fp + 0) + (u32)(2) * 4u), pp_ld_f32(((player + 8 /*Player.position*/) + (u32)(2) * 4u)));
                                    pp_st_f32(((_fp + 0) + (u32)(0) * 4u), (pp_ld_f32(((_fp + 0) + (u32)(0) * 4u)) + (pp_ld_f32((((player + 44 /*Player.matrix*/) + (u32)(0) * 12u) + (u32)(0) * 4u)) * pp_ld_f32(((puff + 68 /*Puff.velocity*/) + (u32)(0) * 4u)))));
                                    pp_st_f32(((_fp + 0) + (u32)(1) * 4u), (pp_ld_f32(((_fp + 0) + (u32)(1) * 4u)) + (pp_ld_f32((((player + 44 /*Player.matrix*/) + (u32)(0) * 12u) + (u32)(1) * 4u)) * pp_ld_f32(((puff + 68 /*Puff.velocity*/) + (u32)(0) * 4u)))));
                                    pp_st_f32(((_fp + 0) + (u32)(2) * 4u), (pp_ld_f32(((_fp + 0) + (u32)(2) * 4u)) + (pp_ld_f32((((player + 44 /*Player.matrix*/) + (u32)(0) * 12u) + (u32)(2) * 4u)) * pp_ld_f32(((puff + 68 /*Puff.velocity*/) + (u32)(0) * 4u)))));
                                    pp_st_f32(((_fp + 0) + (u32)(0) * 4u), (pp_ld_f32(((_fp + 0) + (u32)(0) * 4u)) + (pp_ld_f32((((player + 44 /*Player.matrix*/) + (u32)(2) * 12u) + (u32)(0) * 4u)) * pp_ld_f32(((puff + 68 /*Puff.velocity*/) + (u32)(2) * 4u)))));
                                    pp_st_f32(((_fp + 0) + (u32)(1) * 4u), (pp_ld_f32(((_fp + 0) + (u32)(1) * 4u)) + (pp_ld_f32((((player + 44 /*Player.matrix*/) + (u32)(2) * 12u) + (u32)(1) * 4u)) * pp_ld_f32(((puff + 68 /*Puff.velocity*/) + (u32)(2) * 4u)))));
                                    pp_st_f32(((_fp + 0) + (u32)(2) * 4u), (pp_ld_f32(((_fp + 0) + (u32)(2) * 4u)) + (pp_ld_f32((((player + 44 /*Player.matrix*/) + (u32)(2) * 12u) + (u32)(2) * 4u)) * pp_ld_f32(((puff + 68 /*Puff.velocity*/) + (u32)(2) * 4u)))));
                                    pp_st_f32(((_fp + 0) + (u32)(0) * 4u), (pp_ld_f32(((_fp + 0) + (u32)(0) * 4u)) + (pp_ld_f32((((player + 44 /*Player.matrix*/) + (u32)(1) * 12u) + (u32)(0) * 4u)) * pp_ld_f32((0x8011744Cu + (u32)(pp_ld_u8(((0x8014A250u + (u32)(car) * 2056u) + 8 /*Car.model*/))) * 4u)))));
                                    pp_st_f32(((_fp + 0) + (u32)(1) * 4u), (pp_ld_f32(((_fp + 0) + (u32)(1) * 4u)) + (pp_ld_f32((((player + 44 /*Player.matrix*/) + (u32)(1) * 12u) + (u32)(1) * 4u)) * pp_ld_f32((0x8011744Cu + (u32)(pp_ld_u8(((0x8014A250u + (u32)(car) * 2056u) + 8 /*Car.model*/))) * 4u)))));
                                    pp_st_f32(((_fp + 0) + (u32)(2) * 4u), (pp_ld_f32(((_fp + 0) + (u32)(2) * 4u)) + (pp_ld_f32((((player + 44 /*Player.matrix*/) + (u32)(1) * 12u) + (u32)(2) * 4u)) * pp_ld_f32((0x8011744Cu + (u32)(pp_ld_u8(((0x8014A250u + (u32)(car) * 2056u) + 8 /*Car.model*/))) * 4u)))));
                                    pp_st_f32(((puff + 40 /*Puff.position*/) + (u32)(0) * 4u), pp_ld_f32(((_fp + 0) + (u32)(0) * 4u)));
                                    pp_st_f32(((puff + 40 /*Puff.position*/) + (u32)(1) * 4u), pp_ld_f32(((_fp + 0) + (u32)(1) * 4u)));
                                    pp_st_f32(((puff + 40 /*Puff.position*/) + (u32)(2) * 4u), pp_ld_f32(((_fp + 0) + (u32)(2) * 4u)));
                                }
                            while (0);
                        }
                    else
                        {
                            ({ u32 _t13 = (puff + 60 /*Puff.life*/); pp_st_f32(_t13, (f32)((f32)pp_ld_f32(_t13) - (f32)(pp_ld_f32(0x8002EB94u)))); });
                            if ((pp_ld_f32((puff + 60 /*Puff.life*/)) <= 0x0.0p+0f))
                                {
kill:
                                    pp_call_v(0x80090088u, "iii", "entity_spawn_callback", 3, pp_ai((u32)(pp_ld_s16((((puff + 52 /*Puff.id*/) + 0 /*Id.part*/) + 2 /*.index*/)))), pp_ai((u32)(0)), pp_ai((u32)(0)));
                                    pp_call_v(0x800AFA84u, "ii", "func_800AFA84", 2, pp_ai((u32)(((u32)(0x8013F1E0u)))), pp_ai((u32)(((u32)(puff)))));
                                    continue;
                                }
                            pp_ld_f32(0x8002EB94u);
                            if ((pp_ld_f32((puff + 60 /*Puff.life*/)) < 0x1.0000000000000p+0f))
                                {
                                    if ((((s32)(pp_ld_u8(((0x8012E700u + (u32)(pp_ld_s32(((puff + 52 /*Puff.id*/) + 0 /*Id.handle*/))) * 68u) + 63 /*Resource.alpha*/)))) >= 9))
                                        {
                                            ({ u32 _t14 = ((0x8012E700u + (u32)(pp_ld_s32(((puff + 52 /*Puff.id*/) + 0 /*Id.handle*/))) * 68u) + 63 /*Resource.alpha*/); pp_st_u8(_t14, (u8)((s32)pp_ld_u8(_t14) - (s32)(9))); });
                                        }
                                }
                            if ((((s32)(type)) == 4))
                                {
                                    ({ u32 _t15 = ((puff + 40 /*Puff.position*/) + (u32)(0) * 4u); pp_st_f32(_t15, (f32)((f32)pp_ld_f32(_t15) + (f32)((pp_func_8008B2E4(0x1.3333340000000p-2f) - 0x1.3333340000000p-3f)))); });
                                    ({ u32 _t16 = ((puff + 40 /*Puff.position*/) + (u32)(1) * 4u); pp_st_f32(_t16, (f32)((f32)pp_ld_f32(_t16) + (f32)(pp_func_8008B2E4(0x1.0000000000000p-2f)))); });
                                    ({ u32 _t17 = ((puff + 40 /*Puff.position*/) + (u32)(2) * 4u); pp_st_f32(_t17, (f32)((f32)pp_ld_f32(_t17) + (f32)((pp_func_8008B2E4(0x1.3333340000000p-3f) - 0x1.3333340000000p-4f)))); });
                                    ({ u32 _t18 = ((0x8012E700u + (u32)(pp_ld_s32(((puff + 52 /*Puff.id*/) + 0 /*Id.handle*/))) * 68u) + 12 /*Resource.scale*/); pp_st_f32(_t18, (f32)((f32)pp_ld_f32(_t18) + (f32)(0x1.99999a0000000p-5f))); });
                                }
                            ({ u32 _t19 = (puff + 64 /*Puff.timer*/); pp_st_f32(_t19, (f32)((f32)pp_ld_f32(_t19) - (f32)(pp_ld_f32(0x8002EB94u)))); });
                            if ((pp_ld_f32((puff + 64 /*Puff.timer*/)) <= 0x0.0p+0f))
                                {
                                    if ((((s32)(pp_ld_s8(0x80156994u))) || (((s32)(pp_ld_s8(0x8014978Cu))) >= 6)))
                                        {
                                            pp_resource_set_frame(pp_ld_s16((((puff + 52 /*Puff.id*/) + 0 /*Id.part*/) + 2 /*.index*/)), pp_ld_u16(((0x80142948u + (u32)(0) * 18u) + (u32)(pp_ld_s16((puff + 86 /*Puff.frame*/))) * 2u)));
                                            if ((pp_ld_u32((puff + 80 /*Puff.flags*/)) & ((u32)(1))))
                                                {
                                                    ({ u32 _t20 = (puff + 86 /*Puff.frame*/); s16 _o = pp_ld_s16(_t20); s16 _n = (s16)(_o + 1); pp_st_s16(_t20, _n); _o; });
                                                    if ((((s32)(pp_ld_s16((puff + 86 /*Puff.frame*/)))) >= 8))
                                                        {
                                                            pp_st_s16((puff + 86 /*Puff.frame*/), ((s16)(0)));
                                                        }
                                                }
                                            else
                                                {
                                                    ({ u32 _t21 = (puff + 86 /*Puff.frame*/); s16 _o = pp_ld_s16(_t21); s16 _n = (s16)(_o - 1); pp_st_s16(_t21, _n); _o; });
                                                    if ((((s32)(pp_ld_s16((puff + 86 /*Puff.frame*/)))) < 0))
                                                        {
                                                            pp_st_s16((puff + 86 /*Puff.frame*/), ((s16)(7)));
                                                        }
                                                }
                                        }
                                    pp_st_f32((puff + 64 /*Puff.timer*/), 0x1.1111000000000p-5f);
                                }
                            if ((((s32)(type)) >= 6))
                                {
                                    ({ u32 _t22 = ((0x8012E700u + (u32)(pp_ld_s32(((puff + 52 /*Puff.id*/) + 0 /*Id.handle*/))) * 68u) + 12 /*Resource.scale*/); pp_st_f32(_t22, (f32)((f32)pp_ld_f32(_t22) + (f32)(0x1.eb851e0000000p-6f))); });
                                }
                            else
                                {
                                    ({ u32 _t23 = ((0x8012E700u + (u32)(pp_ld_s32(((puff + 52 /*Puff.id*/) + 0 /*Id.handle*/))) * 68u) + 12 /*Resource.scale*/); pp_st_f32(_t23, (f32)((f32)pp_ld_f32(_t23) + (f32)(0x1.99999a0000000p-5f))); });
                                }
                            ({ u32 _t24 = ((puff + 40 /*Puff.position*/) + (u32)(0) * 4u); pp_st_f32(_t24, (f32)((f32)pp_ld_f32(_t24) + (f32)((pp_ld_f32(((puff + 68 /*Puff.velocity*/) + (u32)(0) * 4u)) * pp_ld_f32(0x8002EB94u))))); });
                            ({ u32 _t25 = ((puff + 40 /*Puff.position*/) + (u32)(1) * 4u); pp_st_f32(_t25, (f32)((f32)pp_ld_f32(_t25) + (f32)((pp_ld_f32(((puff + 68 /*Puff.velocity*/) + (u32)(1) * 4u)) * pp_ld_f32(0x8002EB94u))))); });
                            ({ u32 _t26 = ((puff + 40 /*Puff.position*/) + (u32)(2) * 4u); pp_st_f32(_t26, (f32)((f32)pp_ld_f32(_t26) + (f32)((pp_ld_f32(((puff + 68 /*Puff.velocity*/) + (u32)(2) * 4u)) * pp_ld_f32(0x8002EB94u))))); });
                        }
            }
    }
}

PPRet pp_thunk_hud_render(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_hud_render();
    return r;
}
const PPPortInfo pp_info_hud_render = { "hud_render", 0x800CADA4u, "", 'v', 32, pp_thunk_hud_render, 'g' };

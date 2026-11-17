/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : hud_render
 *   ROM addr : 0x800CADA4   size: 2420 bytes   image: game (0x80086A50)
 *   subsystem: hud
 *   source   : SFRush2049-decomp/src/blob/hud_render.c (byte-matched; lock src/blob/hud_render.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/hud/hud_render.c (see docs/058). */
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
        pp_st_s32(0x8011735Cu, pp_ld_s32(0x8011735Cu) * 1103515245 + 12345);
        return (pp_ld_s32(0x8011735Cu) >> 16) & 32767;
    }
}

static /* func_8008B2E4 @ 0x8008B2E4: mechanically ported by port.py */
f32 pp_func_8008B2E4(f32 max)
{
    {
        f32 rannum;
        rannum = ((f32)(pp_func_8008B2B4() & 32767) * max) / 32768.0f;
        return rannum;
    }
}

static /* resource_set_frame @ 0x00000000: mechanically ported by port.py */
void pp_resource_set_frame(s16 index, u16 frame)
{
    {
        pp_st_s16(0x8012E700u + (u32)index * 68u + 20 /*Resource.frame*/, (s16)frame);
    }
}

static /* vadd @ 0x00000000: mechanically ported by port.py */
void pp_vadd(u32 a, u32 b, u32 out)
{
    {
        pp_st_f32(out + 0 * 4u, pp_ld_f32(a + 0 * 4u) + pp_ld_f32(b + 0 * 4u));
        pp_st_f32(out + 1 * 4u, pp_ld_f32(a + 1 * 4u) + pp_ld_f32(b + 1 * 4u));
        pp_st_f32(out + 2 * 4u, pp_ld_f32(a + 2 * 4u) + pp_ld_f32(b + 2 * 4u));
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
        for (puff = pp_ld_u32(0x8013F1F0u); puff != 0; puff = next)
            {
                next = pp_ld_u32(puff + 0 /*Puff.next*/);
                car = pp_ld_s16(puff + 84 /*Puff.car*/);
                type = (s16)((pp_ld_u32(puff + 80 /*Puff.flags*/) >> 17) & 15);
                if (pp_ld_u32(puff + 80 /*Puff.flags*/) & 16)
                    {
                        player = 0x80152818u + (u32)car * 952u;
                        speed = (s16)(pp_ld_s16(player + 248 /*Player.speed*/) >> 2);
                        aspeed = pp_f2i_s16(fabsf((f32)speed));
                        if (pp_ld_s8(player + 861 /*Player.view*/) < 2)
                            {
                                pp_call_v(0x8008AE8Cu, "iii", "model_data_load", 3, pp_ai((u32)pp_ld_s32(puff + 52 /*Puff.id*/ + 0 /*Id.handle*/)), pp_ai(1), pp_ai((u32)(1 << (pp_ld_s8(player + 860 /*Player.slot*/) & 31))));
                            }
                        else
                            {
                                pp_call_v(0x8008B0D8u, "iii", "model_transform_setup", 3, pp_ai((u32)pp_ld_s32(puff + 52 /*Puff.id*/ + 0 /*Id.handle*/)), pp_ai(0), pp_ai((u32)(1 << (pp_ld_s8(player + 860 /*Player.slot*/) & 31))));
                            }
                        if (pp_ld_u16(0x8014A250u + (u32)car * 2056u + 1564 /*Car.exhaust*/ + (u32)type * 2u) != 2 || aspeed < 10)
                            {
                                switch ((s32)type)
                                    {
                                        case 0:
                                            pp_st_u32(0x801392D8u + (u32)car * 4u, pp_ld_u32(0x801392D8u + (u32)car * 4u) & (u32)~256);
                                        break;
                                        case 1:
                                            pp_st_u32(0x801392D8u + (u32)car * 4u, pp_ld_u32(0x801392D8u + (u32)car * 4u) & (u32)~512);
                                        break;
                                        case 2:
                                            pp_st_u32(0x801392D8u + (u32)car * 4u, pp_ld_u32(0x801392D8u + (u32)car * 4u) & (u32)~1024);
                                        break;
                                        case 3:
                                            pp_st_u32(0x801392D8u + (u32)car * 4u, pp_ld_u32(0x801392D8u + (u32)car * 4u) & (u32)~2048);
                                        break;
                                    }
                                goto kill;
                            }
                        pp_st_f32(_fp + 12 + 0 * 4u, pp_ld_f32(player + 20 /*Player.direction*/ + 0 * 4u));
                        pp_st_f32(_fp + 12 + 1 * 4u, pp_ld_f32(player + 20 /*Player.direction*/ + 1 * 4u));
                        pp_st_f32(_fp + 12 + 2 * 4u, pp_ld_f32(player + 20 /*Player.direction*/ + 2 * 4u));
                        pp_call_f(0x8008E0B8u, "i", "func_8008E0B8", 1, pp_ai(_fp + 12));
                        pp_call_v(0x8008B4C4u, "ii", "vector_normalize_length", 2, pp_ai(_fp + 12), pp_ai(_fp + 52));
                        pp_call_v(0x8008D6B0u, "ii", "math_utility", 2, pp_ai(_fp + 52), pp_ai(puff + 4 /*Puff.matrix*/));
                        if (aspeed < 90)
                            {
                                if (speed < 0)
                                    {
                                        scale = ((f32)(s32)aspeed / 7.0e1f) * 0.75f + 0.25f;
                                    }
                                else
                                    {
                                        scale = ((f32)(s32)aspeed / 9.0e1f) * 0.85f + 0.15f;
                                    }
                                for (i = 0; i < 3; i++)
                                    {
                                        for (j = 0; j < 3; j++)
                                            {
                                                pp_st_f32(puff + 4 /*Puff.matrix*/ + (u32)i * 12u + (u32)j * 4u, pp_ld_f32(puff + 4 /*Puff.matrix*/ + (u32)i * 12u + (u32)j * 4u) * scale);
                                            }
                                    }
                            }
                        pp_st_f32(puff + 40 /*Puff.position*/ + 0 * 4u, pp_ld_f32(player + 116 /*Player.exhaust*/ + (u32)type * 12u + 0 * 4u));
                        pp_st_f32(puff + 40 /*Puff.position*/ + 1 * 4u, pp_ld_f32(player + 116 /*Player.exhaust*/ + (u32)type * 12u + 1 * 4u));
                        pp_st_f32(puff + 40 /*Puff.position*/ + 2 * 4u, pp_ld_f32(player + 116 /*Player.exhaust*/ + (u32)type * 12u + 2 * 4u));
                        pp_vadd(puff + 40 /*Puff.position*/, puff + 68 /*Puff.velocity*/, puff + 40 /*Puff.position*/);
                        pp_st_f32(puff + 40 /*Puff.position*/ + 1 * 4u, pp_ld_f32(puff + 40 /*Puff.position*/ + 1 * 4u) + 1.25f);
                        pp_st_f32(puff + 64 /*Puff.timer*/, pp_ld_f32(puff + 64 /*Puff.timer*/) - pp_ld_f32(0x8002EB94u));
                        if (pp_ld_f32(puff + 64 /*Puff.timer*/) <= 0.0f)
                            {
                                pp_resource_set_frame(pp_ld_s16(puff + 52 /*Puff.id*/ + 0 /*Id.part*/ + 2 /*.index*/), pp_ld_u16(0x80142948u + 1 * 18u + (u32)pp_ld_s16(puff + 86 /*Puff.frame*/) * 2u));
                                pp_st_s16(puff + 86 /*Puff.frame*/, (s16)(pp_ld_s16(puff + 86 /*Puff.frame*/) + 1));
                                if (pp_ld_s16(puff + 86 /*Puff.frame*/) >= 8)
                                    {
                                        pp_st_s16(puff + 86 /*Puff.frame*/, 0);
                                    }
                                pp_st_f32(puff + 64 /*Puff.timer*/, 0.0333333f);
                            }
                    }
                else
                    if (type == 5)
                        {
                            do
                                {
                                    if (!pp_ld_s8(0x8014A250u + (u32)car * 2056u + 1600 /*Car.enabled*/))
                                        {
                                            goto kill;
                                        }
                                    if (pp_ld_s16(puff + 86 /*Puff.frame*/) == -1)
                                        {
                                            if (pp_ld_f32(0x8012E700u + (u32)pp_ld_s32(puff + 52 /*Puff.id*/ + 0 /*Id.handle*/) * 68u + 12 /*Resource.scale*/) < pp_ld_f32(puff + 60 /*Puff.life*/))
                                                {
                                                    ({ u32 _t9 = 0x8012E700u + (u32)pp_ld_s32(puff + 52 /*Puff.id*/ + 0 /*Id.handle*/) * 68u + 12 /*Resource.scale*/; pp_st_f32(_t9, pp_ld_f32(_t9) + 0.04f); });
                                                }
                                            else
                                                {
                                                    pp_st_s16(puff + 86 /*Puff.frame*/, 0);
                                                }
                                        }
                                    else
                                        {
                                            if (pp_ld_s16(puff + 86 /*Puff.frame*/) < 8)
                                                {
                                                    ({ u32 _t10 = 0x8012E700u + (u32)pp_ld_s32(puff + 52 /*Puff.id*/ + 0 /*Id.handle*/) * 68u + 12 /*Resource.scale*/; pp_st_f32(_t10, pp_ld_f32(_t10) - 0.03f); });
                                                }
                                            else
                                                {
                                                    ({ u32 _t11 = 0x8012E700u + (u32)pp_ld_s32(puff + 52 /*Puff.id*/ + 0 /*Id.handle*/) * 68u + 12 /*Resource.scale*/; pp_st_f32(_t11, pp_ld_f32(_t11) + 0.03f); });
                                                }
                                            if (pp_ld_s16(puff + 86 /*Puff.frame*/) >= 14)
                                                {
                                                    pp_st_s16(puff + 86 /*Puff.frame*/, 0);
                                                }
                                            else
                                                {
                                                    pp_st_s16(puff + 86 /*Puff.frame*/, (s16)(pp_ld_s16(puff + 86 /*Puff.frame*/) + 1));
                                                }
                                        }
                                    player = 0x80152818u + (u32)car * 952u;
                                    pp_st_f32(_fp + 0 + 0 * 4u, pp_ld_f32(player + 8 /*Player.position*/ + 0 * 4u));
                                    pp_st_f32(_fp + 0 + 1 * 4u, pp_ld_f32(player + 8 /*Player.position*/ + 1 * 4u));
                                    pp_st_f32(_fp + 0 + 2 * 4u, pp_ld_f32(player + 8 /*Player.position*/ + 2 * 4u));
                                    pp_st_f32(_fp + 0 + 0 * 4u, pp_ld_f32(_fp + 0 + 0 * 4u) + pp_ld_f32(player + 44 /*Player.matrix*/ + 0 * 12u + 0 * 4u) * pp_ld_f32(puff + 68 /*Puff.velocity*/ + 0 * 4u));
                                    pp_st_f32(_fp + 0 + 1 * 4u, pp_ld_f32(_fp + 0 + 1 * 4u) + pp_ld_f32(player + 44 /*Player.matrix*/ + 0 * 12u + 1 * 4u) * pp_ld_f32(puff + 68 /*Puff.velocity*/ + 0 * 4u));
                                    pp_st_f32(_fp + 0 + 2 * 4u, pp_ld_f32(_fp + 0 + 2 * 4u) + pp_ld_f32(player + 44 /*Player.matrix*/ + 0 * 12u + 2 * 4u) * pp_ld_f32(puff + 68 /*Puff.velocity*/ + 0 * 4u));
                                    pp_st_f32(_fp + 0 + 0 * 4u, pp_ld_f32(_fp + 0 + 0 * 4u) + pp_ld_f32(player + 44 /*Player.matrix*/ + 2 * 12u + 0 * 4u) * pp_ld_f32(puff + 68 /*Puff.velocity*/ + 2 * 4u));
                                    pp_st_f32(_fp + 0 + 1 * 4u, pp_ld_f32(_fp + 0 + 1 * 4u) + pp_ld_f32(player + 44 /*Player.matrix*/ + 2 * 12u + 1 * 4u) * pp_ld_f32(puff + 68 /*Puff.velocity*/ + 2 * 4u));
                                    pp_st_f32(_fp + 0 + 2 * 4u, pp_ld_f32(_fp + 0 + 2 * 4u) + pp_ld_f32(player + 44 /*Player.matrix*/ + 2 * 12u + 2 * 4u) * pp_ld_f32(puff + 68 /*Puff.velocity*/ + 2 * 4u));
                                    pp_st_f32(_fp + 0 + 0 * 4u, pp_ld_f32(_fp + 0 + 0 * 4u) + pp_ld_f32(player + 44 /*Player.matrix*/ + 1 * 12u + 0 * 4u) * pp_ld_f32(0x8011744Cu + pp_ld_u8(0x8014A250u + (u32)car * 2056u + 8 /*Car.model*/) * 4u));
                                    pp_st_f32(_fp + 0 + 1 * 4u, pp_ld_f32(_fp + 0 + 1 * 4u) + pp_ld_f32(player + 44 /*Player.matrix*/ + 1 * 12u + 1 * 4u) * pp_ld_f32(0x8011744Cu + pp_ld_u8(0x8014A250u + (u32)car * 2056u + 8 /*Car.model*/) * 4u));
                                    pp_st_f32(_fp + 0 + 2 * 4u, pp_ld_f32(_fp + 0 + 2 * 4u) + pp_ld_f32(player + 44 /*Player.matrix*/ + 1 * 12u + 2 * 4u) * pp_ld_f32(0x8011744Cu + pp_ld_u8(0x8014A250u + (u32)car * 2056u + 8 /*Car.model*/) * 4u));
                                    pp_st_f32(puff + 40 /*Puff.position*/ + 0 * 4u, pp_ld_f32(_fp + 0 + 0 * 4u));
                                    pp_st_f32(puff + 40 /*Puff.position*/ + 1 * 4u, pp_ld_f32(_fp + 0 + 1 * 4u));
                                    pp_st_f32(puff + 40 /*Puff.position*/ + 2 * 4u, pp_ld_f32(_fp + 0 + 2 * 4u));
                                }
                            while (0);
                        }
                    else
                        {
                            pp_st_f32(puff + 60 /*Puff.life*/, pp_ld_f32(puff + 60 /*Puff.life*/) - pp_ld_f32(0x8002EB94u));
                            if (pp_ld_f32(puff + 60 /*Puff.life*/) <= 0.0f)
                                {
kill:
                                    pp_call_v(0x80090088u, "iii", "entity_spawn_callback", 3, pp_ai((u32)pp_ld_s16(puff + 52 /*Puff.id*/ + 0 /*Id.part*/ + 2 /*.index*/)), pp_ai(0), pp_ai(0));
                                    pp_call_v(0x800AFA84u, "ii", "func_800AFA84", 2, pp_ai(0x8013F1E0u), pp_ai(puff));
                                    continue;
                                }
                            pp_ld_f32(0x8002EB94u);
                            if (pp_ld_f32(puff + 60 /*Puff.life*/) < 1.0f)
                                {
                                    if (pp_ld_u8(0x8012E700u + (u32)pp_ld_s32(puff + 52 /*Puff.id*/ + 0 /*Id.handle*/) * 68u + 63 /*Resource.alpha*/) >= 9)
                                        {
                                            ({ u32 _t14 = 0x8012E700u + (u32)pp_ld_s32(puff + 52 /*Puff.id*/ + 0 /*Id.handle*/) * 68u + 63 /*Resource.alpha*/; pp_st_u8(_t14, (u8)(pp_ld_u8(_t14) - 9)); });
                                        }
                                }
                            if (type == 4)
                                {
                                    ({ u32 _t15 = puff + 40 /*Puff.position*/ + 0 * 4u; pp_st_f32(_t15, pp_ld_f32(_t15) + (pp_func_8008B2E4(0.3f) - 0.15f)); });
                                    ({ u32 _t16 = puff + 40 /*Puff.position*/ + 1 * 4u; pp_st_f32(_t16, pp_ld_f32(_t16) + pp_func_8008B2E4(0.25f)); });
                                    ({ u32 _t17 = puff + 40 /*Puff.position*/ + 2 * 4u; pp_st_f32(_t17, pp_ld_f32(_t17) + (pp_func_8008B2E4(0.15f) - 0.075f)); });
                                    ({ u32 _t18 = 0x8012E700u + (u32)pp_ld_s32(puff + 52 /*Puff.id*/ + 0 /*Id.handle*/) * 68u + 12 /*Resource.scale*/; pp_st_f32(_t18, pp_ld_f32(_t18) + 0.05f); });
                                }
                            pp_st_f32(puff + 64 /*Puff.timer*/, pp_ld_f32(puff + 64 /*Puff.timer*/) - pp_ld_f32(0x8002EB94u));
                            if (pp_ld_f32(puff + 64 /*Puff.timer*/) <= 0.0f)
                                {
                                    if (pp_ld_s8(0x80156994u) || pp_ld_s8(0x8014978Cu) >= 6)
                                        {
                                            pp_resource_set_frame(pp_ld_s16(puff + 52 /*Puff.id*/ + 0 /*Id.part*/ + 2 /*.index*/), pp_ld_u16(0x80142948u + 0 * 18u + (u32)pp_ld_s16(puff + 86 /*Puff.frame*/) * 2u));
                                            if (pp_ld_u32(puff + 80 /*Puff.flags*/) & 1)
                                                {
                                                    pp_st_s16(puff + 86 /*Puff.frame*/, (s16)(pp_ld_s16(puff + 86 /*Puff.frame*/) + 1));
                                                    if (pp_ld_s16(puff + 86 /*Puff.frame*/) >= 8)
                                                        {
                                                            pp_st_s16(puff + 86 /*Puff.frame*/, 0);
                                                        }
                                                }
                                            else
                                                {
                                                    pp_st_s16(puff + 86 /*Puff.frame*/, (s16)(pp_ld_s16(puff + 86 /*Puff.frame*/) - 1));
                                                    if (pp_ld_s16(puff + 86 /*Puff.frame*/) < 0)
                                                        {
                                                            pp_st_s16(puff + 86 /*Puff.frame*/, 7);
                                                        }
                                                }
                                        }
                                    pp_st_f32(puff + 64 /*Puff.timer*/, 0.0333333f);
                                }
                            if (type >= 6)
                                {
                                    ({ u32 _t22 = 0x8012E700u + (u32)pp_ld_s32(puff + 52 /*Puff.id*/ + 0 /*Id.handle*/) * 68u + 12 /*Resource.scale*/; pp_st_f32(_t22, pp_ld_f32(_t22) + 0.03f); });
                                }
                            else
                                {
                                    ({ u32 _t23 = 0x8012E700u + (u32)pp_ld_s32(puff + 52 /*Puff.id*/ + 0 /*Id.handle*/) * 68u + 12 /*Resource.scale*/; pp_st_f32(_t23, pp_ld_f32(_t23) + 0.05f); });
                                }
                            pp_st_f32(puff + 40 /*Puff.position*/ + 0 * 4u, pp_ld_f32(puff + 40 /*Puff.position*/ + 0 * 4u) + pp_ld_f32(puff + 68 /*Puff.velocity*/ + 0 * 4u) * pp_ld_f32(0x8002EB94u));
                            pp_st_f32(puff + 40 /*Puff.position*/ + 1 * 4u, pp_ld_f32(puff + 40 /*Puff.position*/ + 1 * 4u) + pp_ld_f32(puff + 68 /*Puff.velocity*/ + 1 * 4u) * pp_ld_f32(0x8002EB94u));
                            pp_st_f32(puff + 40 /*Puff.position*/ + 2 * 4u, pp_ld_f32(puff + 40 /*Puff.position*/ + 2 * 4u) + pp_ld_f32(puff + 68 /*Puff.velocity*/ + 2 * 4u) * pp_ld_f32(0x8002EB94u));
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

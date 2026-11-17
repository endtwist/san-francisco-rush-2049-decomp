/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : crash_detect
 *   ROM addr : 0x800E0B20   size: 1580 bytes   image: game (0x80086A50)
 *   subsystem: physics
 *   source   : SFRush2049-decomp/src/blob/groups/codex_large_crash_state/group.c (byte-matched; lock src/blob/groups/codex_large_crash_state/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/physics/crash_detect_generated.c (see docs/058). */
#include "pp_rt.h"

static void pp_battle_kill_credit(s8 a, s8 b, s8 c);
void pp_crash_detect(u32 arg0);

static /* effect_cleanup @ 0x800C55E4: mechanically ported by port.py */
void pp_battle_kill_credit(s8 a, s8 b, s8 c)
{
    {
        if (pp_ld_s32(0x8014A110u) == 6 || pp_ld_s32(0x8014A110u) == 4)
            {
                pp_call_v(0x803914B4u, "iii", "func_803914B4", 3, pp_ai((u32)a), pp_ai((u32)b), pp_ai((u32)c));
            }
    }
}

/* crash_detect @ 0x800E0B20: mechanically ported by port.py */
void pp_crash_detect(u32 arg0)
{
    {
        u32 model;
        f32 magnitude;
        s32 level;
        s16 mask;
        s16 i;
        f32 threshold;
        f32 sample;
        f32 sum;
        s32 count;
        f32 pairs;
        model = arg0;
        level = 0;
        mask = 0;
        if (pp_ld_s8(0x80152818u + (u32)pp_ld_s16(model + 1990 * 1u) * 952u + 857 /*CarView.state*/) != 0)
            {
                return;
            }
        for (i = 0; i < 4; i++)
            {
                if (pp_ld_f32(model + 1500 * 1u + (u32)i * 4u) > 1.2f && level < 3)
                    {
                        level = 3;
                        mask = (s16)(mask | (1 << (i & 31)));
                    }
                else
                    if (pp_ld_f32(model + 1500 * 1u + (u32)i * 4u) > 0.9f && level < 2)
                        {
                            level = 2;
                            mask = (s16)(mask | (1 << (i & 31)));
                        }
                    else
                        if (pp_ld_f32(model + 1500 * 1u + (u32)i * 4u) > 0.6f && level < 1)
                            {
                                level = 1;
                                mask = (s16)(mask | (1 << (i & 31)));
                            }
            }
        pp_st_s16(model + 1604 * 1u, mask);
        pp_st_s8(model + 1602 * 1u, (s8)level);
        magnitude = pp_call_f(0x8008B3C8u, "i", "vec3_length", 1, pp_ai(model + 16 * 1u));
        if (magnitude > pp_ld_f32(model + 1596 * 1u))
            {
                threshold = pp_ld_f32(model + 1596 * 1u) * 0.15f;
                count = 0;
                sum = 0.0f;
                sample = pp_call_f(0x8008B3C8u, "i", "vec3_length", 1, pp_ai(model + 100 * 1u));
                if (sample > threshold)
                    {
                        sum = sum + sample;
                        count++;
                    }
                sample = pp_call_f(0x8008B3C8u, "i", "vec3_length", 1, pp_ai(model + 112 * 1u));
                if (sample > threshold)
                    {
                        sum = sum + sample;
                        count++;
                    }
                sample = pp_call_f(0x8008B3C8u, "i", "vec3_length", 1, pp_ai(model + 124 * 1u));
                if (sample > threshold)
                    {
                        sum = sum + sample;
                        count++;
                    }
                sample = pp_call_f(0x8008B3C8u, "i", "vec3_length", 1, pp_ai(model + 136 * 1u));
                if (sample > threshold)
                    {
                        sum = sum + sample;
                        count++;
                    }
                if (count >= 4)
                    {
                        magnitude = magnitude - sum * 0.4f;
                    }
                else
                    if (count >= 3)
                        {
                            magnitude = magnitude - sum * 0.2f;
                        }
            }
        if ((pp_ld_s32(0x8014A110u) != 6 && magnitude > pp_ld_f32(model + 1596 * 1u)) || (pp_ld_s32(0x8014A110u) != 6 && (pp_ld_f32(model + 1008 * 1u) > 4.0e2f || pp_ld_f32(model + 80 * 1u) > 1.0e1f || pp_ld_f32(model + 80 * 1u) < -1.0e1f)))
            {
                if (!pp_ld_s8(model + 1600 * 1u) && (pp_ld_s8(model + 1996 * 1u) != 2 || !pp_ld_s8(0x80142B00u)))
                    {
                        pp_st_s8(model + 1600 * 1u, 1);
                    }
            }
        pp_st_s8(model + 1601 * 1u, 0);
        pairs = 0.0f;
        if (pp_ld_f32(model + 224 * 1u) < -7.0e2f || pp_ld_f32(model + 236 * 1u) < -7.0e2f || pp_ld_f32(model + 200 * 1u) < -7.0e2f || pp_ld_f32(model + 212 * 1u) < -7.0e2f)
            {
                pairs = 1.0f;
                if (pp_ld_f32(model + 1520 * 1u) > 3.0f && pp_ld_f32(model + 1520 * 1u) < 5.0f && pp_ld_f32(model + 1524 * 1u) > 3.0f && pp_ld_f32(model + 1524 * 1u) < 5.0f)
                    {
                        pairs = pairs + 1.0f;
                    }
                if (pp_ld_f32(model + 1516 * 1u) > 3.0f && pp_ld_f32(model + 1516 * 1u) < 5.0f && pp_ld_f32(model + 1528 * 1u) > 3.0f && pp_ld_f32(model + 1528 * 1u) < 5.0f)
                    {
                        pairs = pairs + 1.0f;
                    }
            }
        if (pairs > 0.0f && pp_ld_f32(model + 764 * 1u) < -0.1f && pp_ld_f32(model + 1008 * 1u) < 5.0f)
            {
                if (!pp_ld_s8(model + 1600 * 1u))
                    {
                        pp_battle_kill_credit((s8)pp_ld_s16(model + 1990 * 1u), (s8)pp_ld_s16(model + 1990 * 1u), -1);
                        pp_st_s8(model + 1600 * 1u, 1);
                    }
                return;
            }
        if (pairs >= 2.0f && pp_ld_f32(model + 1008 * 1u) < 4.0e1f)
            {
                if (!pp_ld_s8(model + 1600 * 1u))
                    {
                        pp_battle_kill_credit((s8)pp_ld_s16(model + 1990 * 1u), (s8)pp_ld_s16(model + 1990 * 1u), -1);
                        pp_st_s8(model + 1600 * 1u, 1);
                    }
                return;
            }
        if (pairs >= 2.0f && pp_ld_f32(model + 764 * 1u) < 0.707f)
            {
                if (pp_ld_f32(model + 1008 * 1u) < 1.0e2f && !pp_ld_s8(model + 1600 * 1u))
                    {
                        pp_battle_kill_credit((s8)pp_ld_s16(model + 1990 * 1u), (s8)pp_ld_s16(model + 1990 * 1u), -1);
                        pp_st_s8(model + 1600 * 1u, 1);
                    }
                pp_st_s8(model + 1601 * 1u, 1);
            }
    }
}

PPRet pp_thunk_crash_detect(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_crash_detect(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_crash_detect = { "crash_detect", 0x800E0B20u, "i", 'v', 32, pp_thunk_crash_detect, 'g' };

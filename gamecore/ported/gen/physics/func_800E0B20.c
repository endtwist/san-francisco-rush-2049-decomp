/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800E0B20
 *   ROM addr : 0x800E0B20   size: 1580 bytes   image: game (0x80086A50)
 *   subsystem: physics
 *   source   : SFRush2049-decomp/src/blob/groups/codex_large_crash_state/group.c (byte-matched; lock src/blob/groups/codex_large_crash_state/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800E0B20.c (see docs/058). */
#include "pp_rt.h"

static void pp_effect_cleanup(s8 a, s8 b, s8 c);
void pp_func_800E0B20(u32 arg0);

static /* effect_cleanup @ 0x800C55E4: mechanically ported by port.py */
void pp_effect_cleanup(s8 a, s8 b, s8 c)
{
    {
        if (((pp_ld_s32(0x8014A110u) == 6) || (pp_ld_s32(0x8014A110u) == 4)))
            {
                pp_call_v(0x803914B4u, "iii", "func_803914B4", 3, pp_ai((u32)(a)), pp_ai((u32)(b)), pp_ai((u32)(c)));
            }
    }
}

/* func_800E0B20 @ 0x800E0B20: mechanically ported by port.py */
void pp_func_800E0B20(u32 arg0)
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
        (model = (u32)(((u32)(arg0))));
        (level = (s32)(0));
        (mask = (s16)(((s16)(0))));
        if ((((s32)(pp_ld_s8(((0x80152818u + (u32)(pp_ld_s16(((u32)((((u32)(model) + (u32)((1990)) * 1u)))))) * 952u) + 857 /*CarView.state*/)))) != 0))
            {
                return;
            }
        for ((i = (s16)(((s16)(0)))); (((s32)(i)) < 4); (i++))
            {
                if (((pp_ld_f32(((((u32)((((u32)(model) + (u32)(1500) * 1u))))) + (u32)(i) * 4u)) > 0x1.3333340000000p+0f) && (level < 3)))
                    {
                        (level = (s32)(3));
                        (mask = (s16)((s32)mask | (s32)((1 << ((((s32)(i))) & 31)))));
                    }
                else
                    if (((pp_ld_f32(((((u32)((((u32)(model) + (u32)(1500) * 1u))))) + (u32)(i) * 4u)) > 0x1.cccccc0000000p-1f) && (level < 2)))
                        {
                            (level = (s32)(2));
                            (mask = (s16)((s32)mask | (s32)((1 << ((((s32)(i))) & 31)))));
                        }
                    else
                        if (((pp_ld_f32(((((u32)((((u32)(model) + (u32)(1500) * 1u))))) + (u32)(i) * 4u)) > 0x1.3333340000000p-1f) && (level < 1)))
                            {
                                (level = (s32)(1));
                                (mask = (s16)((s32)mask | (s32)((1 << ((((s32)(i))) & 31)))));
                            }
            }
        pp_st_s16(((u32)((((u32)(model) + (u32)((1604)) * 1u)))), mask);
        pp_st_s8(((u32)((((u32)(model) + (u32)((1602)) * 1u)))), ((s8)(level)));
        (magnitude = (f32)(pp_call_f(0x8008B3C8u, "i", "func_8008B3C8", 1, pp_ai((u32)((((u32)((((u32)(model) + (u32)((16)) * 1u))))))))));
        if ((magnitude > pp_ld_f32(((u32)((((u32)(model) + (u32)((1596)) * 1u)))))))
            {
                (threshold = (f32)((pp_ld_f32(((u32)((((u32)(model) + (u32)((1596)) * 1u))))) * 0x1.3333340000000p-3f)));
                (count = (s32)(0));
                (sum = (f32)(0x0.0p+0f));
                (sample = (f32)(pp_call_f(0x8008B3C8u, "i", "func_8008B3C8", 1, pp_ai((u32)((((u32)((((u32)(model) + (u32)((100)) * 1u))))))))));
                if ((sample > threshold))
                    {
                        (sum = (f32)((f32)sum + (f32)(sample)));
                        (count++);
                    }
                (sample = (f32)(pp_call_f(0x8008B3C8u, "i", "func_8008B3C8", 1, pp_ai((u32)((((u32)((((u32)(model) + (u32)((112)) * 1u))))))))));
                if ((sample > threshold))
                    {
                        (sum = (f32)((f32)sum + (f32)(sample)));
                        (count++);
                    }
                (sample = (f32)(pp_call_f(0x8008B3C8u, "i", "func_8008B3C8", 1, pp_ai((u32)((((u32)((((u32)(model) + (u32)((124)) * 1u))))))))));
                if ((sample > threshold))
                    {
                        (sum = (f32)((f32)sum + (f32)(sample)));
                        (count++);
                    }
                (sample = (f32)(pp_call_f(0x8008B3C8u, "i", "func_8008B3C8", 1, pp_ai((u32)((((u32)((((u32)(model) + (u32)((136)) * 1u))))))))));
                if ((sample > threshold))
                    {
                        (sum = (f32)((f32)sum + (f32)(sample)));
                        (count++);
                    }
                if ((count >= 4))
                    {
                        (magnitude = (f32)((f32)magnitude - (f32)((sum * 0x1.99999a0000000p-2f))));
                    }
                else
                    if ((count >= 3))
                        {
                            (magnitude = (f32)((f32)magnitude - (f32)((sum * 0x1.99999a0000000p-3f))));
                        }
            }
        if (((((pp_ld_s32(0x8014A110u) != 6) && (magnitude > pp_ld_f32(((u32)((((u32)(model) + (u32)((1596)) * 1u)))))))) || (((pp_ld_s32(0x8014A110u) != 6) && ((((pp_ld_f32(((u32)((((u32)(model) + (u32)((1008)) * 1u))))) > 0x1.9000000000000p+8f) || (pp_ld_f32(((u32)((((u32)(model) + (u32)((80)) * 1u))))) > 0x1.4000000000000p+3f)) || (pp_ld_f32(((u32)((((u32)(model) + (u32)((80)) * 1u))))) < (-0x1.4000000000000p+3f))))))))
            {
                if (((!pp_ld_s8(((u32)((((u32)(model) + (u32)((1600)) * 1u)))))) && (((((s32)(pp_ld_s8(((u32)((((u32)(model) + (u32)((1996)) * 1u))))))) != 2) || (!pp_ld_s8(0x80142B00u))))))
                    {
                        pp_st_s8(((u32)((((u32)(model) + (u32)((1600)) * 1u)))), ((s8)(1)));
                    }
            }
        pp_st_s8(((u32)((((u32)(model) + (u32)((1601)) * 1u)))), ((s8)(0)));
        (pairs = (f32)(0x0.0p+0f));
        if (((((pp_ld_f32(((u32)((((u32)(model) + (u32)((224)) * 1u))))) < (-0x1.5e00000000000p+9f)) || (pp_ld_f32(((u32)((((u32)(model) + (u32)((236)) * 1u))))) < (-0x1.5e00000000000p+9f))) || (pp_ld_f32(((u32)((((u32)(model) + (u32)((200)) * 1u))))) < (-0x1.5e00000000000p+9f))) || (pp_ld_f32(((u32)((((u32)(model) + (u32)((212)) * 1u))))) < (-0x1.5e00000000000p+9f))))
            {
                (pairs = (f32)(0x1.0000000000000p+0f));
                if (((((pp_ld_f32(((u32)((((u32)(model) + (u32)((1520)) * 1u))))) > 0x1.8000000000000p+1f) && (pp_ld_f32(((u32)((((u32)(model) + (u32)((1520)) * 1u))))) < 0x1.4000000000000p+2f)) && (pp_ld_f32(((u32)((((u32)(model) + (u32)((1524)) * 1u))))) > 0x1.8000000000000p+1f)) && (pp_ld_f32(((u32)((((u32)(model) + (u32)((1524)) * 1u))))) < 0x1.4000000000000p+2f)))
                    {
                        (pairs = (f32)((f32)pairs + (f32)(0x1.0000000000000p+0f)));
                    }
                if (((((pp_ld_f32(((u32)((((u32)(model) + (u32)((1516)) * 1u))))) > 0x1.8000000000000p+1f) && (pp_ld_f32(((u32)((((u32)(model) + (u32)((1516)) * 1u))))) < 0x1.4000000000000p+2f)) && (pp_ld_f32(((u32)((((u32)(model) + (u32)((1528)) * 1u))))) > 0x1.8000000000000p+1f)) && (pp_ld_f32(((u32)((((u32)(model) + (u32)((1528)) * 1u))))) < 0x1.4000000000000p+2f)))
                    {
                        (pairs = (f32)((f32)pairs + (f32)(0x1.0000000000000p+0f)));
                    }
            }
        if ((((pairs > 0x0.0p+0f) && (pp_ld_f32(((u32)((((u32)(model) + (u32)((764)) * 1u))))) < (-0x1.99999a0000000p-4f))) && (pp_ld_f32(((u32)((((u32)(model) + (u32)((1008)) * 1u))))) < 0x1.4000000000000p+2f)))
            {
                if ((!pp_ld_s8(((u32)((((u32)(model) + (u32)((1600)) * 1u)))))))
                    {
                        pp_effect_cleanup(((s8)(pp_ld_s16(((u32)((((u32)(model) + (u32)((1990)) * 1u))))))), ((s8)(pp_ld_s16(((u32)((((u32)(model) + (u32)((1990)) * 1u))))))), ((s8)((-1))));
                        pp_st_s8(((u32)((((u32)(model) + (u32)((1600)) * 1u)))), ((s8)(1)));
                    }
                return;
            }
        if (((pairs >= 0x1.0000000000000p+1f) && (pp_ld_f32(((u32)((((u32)(model) + (u32)((1008)) * 1u))))) < 0x1.4000000000000p+5f)))
            {
                if ((!pp_ld_s8(((u32)((((u32)(model) + (u32)((1600)) * 1u)))))))
                    {
                        pp_effect_cleanup(((s8)(pp_ld_s16(((u32)((((u32)(model) + (u32)((1990)) * 1u))))))), ((s8)(pp_ld_s16(((u32)((((u32)(model) + (u32)((1990)) * 1u))))))), ((s8)((-1))));
                        pp_st_s8(((u32)((((u32)(model) + (u32)((1600)) * 1u)))), ((s8)(1)));
                    }
                return;
            }
        if (((pairs >= 0x1.0000000000000p+1f) && (pp_ld_f32(((u32)((((u32)(model) + (u32)((764)) * 1u))))) < 0x1.69fbe80000000p-1f)))
            {
                if (((pp_ld_f32(((u32)((((u32)(model) + (u32)((1008)) * 1u))))) < 0x1.9000000000000p+6f) && (!pp_ld_s8(((u32)((((u32)(model) + (u32)((1600)) * 1u))))))))
                    {
                        pp_effect_cleanup(((s8)(pp_ld_s16(((u32)((((u32)(model) + (u32)((1990)) * 1u))))))), ((s8)(pp_ld_s16(((u32)((((u32)(model) + (u32)((1990)) * 1u))))))), ((s8)((-1))));
                        pp_st_s8(((u32)((((u32)(model) + (u32)((1600)) * 1u)))), ((s8)(1)));
                    }
                pp_st_s8(((u32)((((u32)(model) + (u32)((1601)) * 1u)))), ((s8)(1)));
            }
    }
}

PPRet pp_thunk_func_800E0B20(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800E0B20((u32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_800E0B20 = { "func_800E0B20", 0x800E0B20u, "i", 'v', 32, pp_thunk_func_800E0B20, 'g' };

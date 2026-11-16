/* GENERATED FILE — build output of tools/port2/loop/gen.py. DO NOT EDIT.
 *   function : func_800E847C
 *   ROM addr : 0x800E847C   size: 2100 bytes   batch: wave2/loop
 *   source   : SFRush2049-decomp/cloud/work/frontier/w10a/func_800E847C/best_group.c:func_800E847C (attempt candidate, NOT byte-matched; sliced)
 *   generator: port.py 1.1 (c17a3b7533) via tools/port2 pre-pass
 * Bar: behavioural identity with the ROM (gamecore/wave2/loop/test.sh oracle).
 * Hand fixes go in gamecore/wave2/loop/overrides/func_800E847C.c. */
#include "pp_rt.h"

void pp_func_800E847C(void);

/* func_800E847C @ 0x800E847C: mechanically ported by port.py */
void pp_func_800E847C(void)
{
    PP_FRAME(_fp, 24);
    {
        s16 i;
        s16 j;
        s16 k;
        s16 l;
        s16 high_index;
        u32 m;
        u32 gc;
        u32 curve;
        f32 value;
        u16 snd_flags;
        f32 bound;
        pp_call_v(0x8000BD90u, "i", "osPfsChecker_full", 1, pp_ai((u32)(((u32)(0x80034840u)))));
        pp_call_v(0x800D4EF4u, "f", "battle_mode_setup", 1, pp_af(pp_ld_f32(0x801543CCu)));
        for ((i = (s16)(((s16)(0)))); (((s32)(i)) < 6); (i++))
            {
                (gc = (u32)((0x80152818u + (u32)(i) * 952u)));
                if (((!pp_ld_s16(((0x8014A250u + (u32)(i) * 2056u) + 1992 /*Model.in_game*/))) || (((s32)(pp_ld_s8((gc + 857 /*CarData.f359*/)))) >= 2)))
                    {
                        continue;
                    }
                (m = (u32)((0x8014A250u + (u32)(i) * 2056u)));
                pp_st_u32((gc + 0 /*CarData.u0*/), pp_ld_u32((m + 1808 /*Model.u710*/)));
                pp_st_f32((gc + 4 /*CarData.f4*/), pp_ld_f32((m + 1812 /*Model.f714*/)));
                pp_st_f32(((gc + 8 /*CarData.dr_pos*/) + (u32)(0) * 4u), pp_ld_f32(((m + 1940 /*Model.pos*/) + (u32)(0) * 4u)));
                pp_st_f32(((gc + 8 /*CarData.dr_pos*/) + (u32)(1) * 4u), pp_ld_f32(((m + 1940 /*Model.pos*/) + (u32)(1) * 4u)));
                pp_st_f32(((gc + 8 /*CarData.dr_pos*/) + (u32)(2) * 4u), pp_ld_f32(((m + 1940 /*Model.pos*/) + (u32)(2) * 4u)));
                pp_st_f32(((gc + 872 /*CarData.f368*/) + (u32)(0) * 4u), pp_ld_f32(((m + 736 /*Model.f2E0*/) + (u32)(0) * 4u)));
                pp_st_f32(((gc + 872 /*CarData.f368*/) + (u32)(1) * 4u), pp_ld_f32(((m + 736 /*Model.f2E0*/) + (u32)(1) * 4u)));
                pp_st_f32(((gc + 872 /*CarData.f368*/) + (u32)(2) * 4u), pp_ld_f32(((m + 736 /*Model.f2E0*/) + (u32)(2) * 4u)));
                pp_st_f32(((m + 736 /*Model.f2E0*/) + (u32)(0) * 4u), ((f32)(0)));
                pp_st_f32(((m + 736 /*Model.f2E0*/) + (u32)(1) * 4u), ((f32)(0)));
                pp_st_f32(((m + 736 /*Model.f2E0*/) + (u32)(2) * 4u), ((f32)(0)));
                pp_call_v(0x8008D6B0u, "ii", "math_utility", 2, pp_ai((u32)(((u32)((m + 1952 /*Model.uvs*/))))), pp_ai((u32)(((u32)((gc + 44 /*CarData.dr_uvs*/))))));
                pp_call_v(0x8008D6B0u, "ii", "math_utility", 2, pp_ai((u32)(((u32)((m + 1952 /*Model.uvs*/))))), pp_ai((u32)(((u32)((gc + 80 /*CarData.uvs2*/))))));
                pp_st_f32(((_fp + 8) + (u32)(0) * 4u), (pp_ld_f32((((m + 100 /*Model.force*/) + (u32)(0) * 12u) + (u32)(0) * 4u)) + pp_ld_f32((((m + 100 /*Model.force*/) + (u32)(1) * 12u) + (u32)(0) * 4u))));
                pp_st_f32(((_fp + 8) + (u32)(1) * 4u), (pp_ld_f32((((m + 100 /*Model.force*/) + (u32)(0) * 12u) + (u32)(1) * 4u)) + pp_ld_f32((((m + 100 /*Model.force*/) + (u32)(1) * 12u) + (u32)(1) * 4u))));
                pp_st_f32(((_fp + 8) + (u32)(2) * 4u), (pp_ld_f32((((m + 100 /*Model.force*/) + (u32)(0) * 12u) + (u32)(2) * 4u)) + pp_ld_f32((((m + 100 /*Model.force*/) + (u32)(1) * 12u) + (u32)(2) * 4u))));
                ({ u32 _t1 = ((_fp + 8) + (u32)(0) * 4u); pp_st_f32(_t1, (f32)((f32)pp_ld_f32(_t1) + (f32)(pp_ld_f32((((m + 100 /*Model.force*/) + (u32)(2) * 12u) + (u32)(0) * 4u))))); });
                ({ u32 _t2 = ((_fp + 8) + (u32)(1) * 4u); pp_st_f32(_t2, (f32)((f32)pp_ld_f32(_t2) + (f32)(pp_ld_f32((((m + 100 /*Model.force*/) + (u32)(2) * 12u) + (u32)(1) * 4u))))); });
                ({ u32 _t3 = ((_fp + 8) + (u32)(2) * 4u); pp_st_f32(_t3, (f32)((f32)pp_ld_f32(_t3) + (f32)(pp_ld_f32((((m + 100 /*Model.force*/) + (u32)(2) * 12u) + (u32)(2) * 4u))))); });
                ({ u32 _t4 = ((_fp + 8) + (u32)(0) * 4u); pp_st_f32(_t4, (f32)((f32)pp_ld_f32(_t4) + (f32)(pp_ld_f32((((m + 100 /*Model.force*/) + (u32)(3) * 12u) + (u32)(0) * 4u))))); });
                ({ u32 _t5 = ((_fp + 8) + (u32)(1) * 4u); pp_st_f32(_t5, (f32)((f32)pp_ld_f32(_t5) + (f32)(pp_ld_f32((((m + 100 /*Model.force*/) + (u32)(3) * 12u) + (u32)(1) * 4u))))); });
                ({ u32 _t6 = ((_fp + 8) + (u32)(2) * 4u); pp_st_f32(_t6, (f32)((f32)pp_ld_f32(_t6) + (f32)(pp_ld_f32((((m + 100 /*Model.force*/) + (u32)(3) * 12u) + (u32)(2) * 4u))))); });
                (curve = (u32)(pp_ld_u32((0x80111560u + (u32)(pp_ld_s8((0x8011156Cu + (u32)(pp_ld_u8((m + 8 /*Model.body*/))) * 1u))) * 4u))));
                (value = (f32)((pp_ld_f32(((_fp + 8) + (u32)(2) * 4u)) - pp_ld_f32((curve + (u32)(0) * 4u)))));
                if ((value > 0x0.0p+0f))
                    {
                        (bound = (f32)(pp_ld_f32((curve + (u32)(2) * 4u))));
                        (value = (f32)((f32)value * (f32)((bound / pp_ld_f32((curve + (u32)(1) * 4u))))));
                        if ((bound < value))
                            {
                                (value = (f32)(bound));
                            }
                    }
                else
                    {
                        (value = (f32)((pp_ld_f32(((_fp + 8) + (u32)(2) * 4u)) - pp_ld_f32((curve + (u32)(3) * 4u)))));
                        if ((value < 0x0.0p+0f))
                            {
                                (bound = (f32)(pp_ld_f32((curve + (u32)(5) * 4u))));
                                (value = (f32)((f32)value * (f32)(((-bound) / pp_ld_f32((curve + (u32)(4) * 4u))))));
                                if ((value < bound))
                                    {
                                        (value = (f32)(bound));
                                    }
                            }
                        else
                            {
                                (value = (f32)(0x0.0p+0f));
                            }
                    }
                pp_st_f32((gc + 224 /*CarData.roll*/), ((pp_ld_f32((gc + 224 /*CarData.roll*/)) * 0x1.3333340000000p-1f) + (0x1.99999a0000000p-2f * value)));
                pp_call_v(0x80090F44u, "fi", "func_80090F44", 2, pp_af(pp_ld_f32((gc + 224 /*CarData.roll*/))), pp_ai((u32)(((u32)((gc + 80 /*CarData.uvs2*/))))));
                (bound = (f32)(pp_ld_f32((curve + (u32)(6) * 4u))));
                (value = (f32)((pp_ld_f32(((_fp + 8) + (u32)(0) * 4u)) - bound)));
                if ((value > 0x0.0p+0f))
                    {
                        (bound = (f32)(pp_ld_f32((curve + (u32)(8) * 4u))));
                        (value = (f32)((f32)value * (f32)(((-bound) / pp_ld_f32((curve + (u32)(7) * 4u))))));
                        if ((bound < value))
                            {
                                (value = (f32)(bound));
                            }
                    }
                else
                    {
                        (value = (f32)((pp_ld_f32(((_fp + 8) + (u32)(0) * 4u)) + bound)));
                        if ((value < 0x0.0p+0f))
                            {
                                (bound = (f32)((-pp_ld_f32((curve + (u32)(8) * 4u)))));
                                (value = (f32)((f32)value * (f32)((bound / pp_ld_f32((curve + (u32)(7) * 4u))))));
                                if ((value < bound))
                                    {
                                        (value = (f32)(bound));
                                    }
                            }
                        else
                            {
                                (value = (f32)(0x0.0p+0f));
                            }
                    }
                pp_st_f32((gc + 228 /*CarData.pitch*/), ((pp_ld_f32((gc + 228 /*CarData.pitch*/)) * 0x1.6666660000000p-1f) + (0x1.3333340000000p-2f * value)));
                pp_call_v(0x8009EA68u, "fi", "func_8009EA68", 2, pp_af(pp_ld_f32((gc + 228 /*CarData.pitch*/))), pp_ai((u32)(((u32)((gc + 80 /*CarData.uvs2*/))))));
                for ((j = (s16)(((s16)(0)))); (((s32)(j)) < 4); (j++))
                    {
                        pp_st_f32((((gc + 176 /*CarData.TIRER*/) + (u32)(j) * 12u) + (u32)(0) * 4u), pp_ld_f32((((pp_ld_u32((m + 0 /*Model.tires*/)) + 112 /*TireData.tirer*/) + (u32)(j) * 12u) + (u32)(0) * 4u)));
                        pp_st_f32((((gc + 176 /*CarData.TIRER*/) + (u32)(j) * 12u) + (u32)(1) * 4u), pp_ld_f32((((pp_ld_u32((m + 0 /*Model.tires*/)) + 112 /*TireData.tirer*/) + (u32)(j) * 12u) + (u32)(1) * 4u)));
                        pp_st_f32((((gc + 176 /*CarData.TIRER*/) + (u32)(j) * 12u) + (u32)(2) * 4u), pp_ld_f32((((pp_ld_u32((m + 0 /*Model.tires*/)) + 112 /*TireData.tirer*/) + (u32)(j) * 12u) + (u32)(2) * 4u)));
                        pp_call_v(0x8009E820u, "iii", "func_8009E820", 3, pp_ai((u32)(((u32)(((pp_ld_u32((m + 0 /*Model.tires*/)) + 112 /*TireData.tirer*/) + (u32)(j) * 12u))))), pp_ai((u32)(((u32)(((gc + 116 /*CarData.dr_tirepos*/) + (u32)(j) * 12u))))), pp_ai((u32)(((u32)((gc + 44 /*CarData.dr_uvs*/))))));
                        pp_st_f32((((gc + 116 /*CarData.dr_tirepos*/) + (u32)(j) * 12u) + (u32)(0) * 4u), (pp_ld_f32((((gc + 116 /*CarData.dr_tirepos*/) + (u32)(j) * 12u) + (u32)(0) * 4u)) + pp_ld_f32(((gc + 8 /*CarData.dr_pos*/) + (u32)(0) * 4u))));
                        pp_st_f32((((gc + 116 /*CarData.dr_tirepos*/) + (u32)(j) * 12u) + (u32)(1) * 4u), (pp_ld_f32((((gc + 116 /*CarData.dr_tirepos*/) + (u32)(j) * 12u) + (u32)(1) * 4u)) + pp_ld_f32(((gc + 8 /*CarData.dr_pos*/) + (u32)(1) * 4u))));
                        pp_st_f32((((gc + 116 /*CarData.dr_tirepos*/) + (u32)(j) * 12u) + (u32)(2) * 4u), (pp_ld_f32((((gc + 116 /*CarData.dr_tirepos*/) + (u32)(j) * 12u) + (u32)(2) * 4u)) + pp_ld_f32(((gc + 8 /*CarData.dr_pos*/) + (u32)(2) * 4u))));
                    }
                pp_st_f32(((gc + 20 /*CarData.dr_acc*/) + (u32)(0) * 4u), pp_ld_f32(((m + 1928 /*Model.acc*/) + (u32)(0) * 4u)));
                pp_st_f32(((gc + 20 /*CarData.dr_acc*/) + (u32)(1) * 4u), pp_ld_f32(((m + 1928 /*Model.acc*/) + (u32)(1) * 4u)));
                pp_st_f32(((gc + 20 /*CarData.dr_acc*/) + (u32)(2) * 4u), pp_ld_f32(((m + 1928 /*Model.acc*/) + (u32)(2) * 4u)));
                pp_st_f32(((gc + 32 /*CarData.dr_vel*/) + (u32)(0) * 4u), pp_ld_f32(((m + 1916 /*Model.vel*/) + (u32)(0) * 4u)));
                pp_st_f32(((gc + 32 /*CarData.dr_vel*/) + (u32)(1) * 4u), pp_ld_f32(((m + 1916 /*Model.vel*/) + (u32)(1) * 4u)));
                pp_st_f32(((gc + 32 /*CarData.dr_vel*/) + (u32)(2) * 4u), pp_ld_f32(((m + 1916 /*Model.vel*/) + (u32)(2) * 4u)));
                if (((((s32)(pp_ld_u8(((0x80153E88u + (u32)(i) * 8u) + 7 /*Slot.b7*/)))) == 0) || (((s32)(pp_ld_u8(((0x80153E88u + (u32)(i) * 8u) + 7 /*Slot.b7*/)))) == 6)))
                    {
                        (high_index = (s16)(((s16)(0))));
                        for ((k = (s16)(((s16)(0)))); (((s32)(k)) < 4); (k++))
                            {
                                pp_st_u16(((gc + 836 /*CarData.sound_flags*/) + (u32)(k) * 2u), pp_ld_u16(((m + 1580 /*Model.sound_flags*/) + (u32)(k) * 2u)));
                                pp_st_s16(((_fp + 0) + (u32)(k) * 2u), ((s16)(0)));
                                if (((((s32)(pp_ld_u16(((m + 1564 /*Model.sviscode*/) + (u32)(k) * 2u)))) != 8) || (((s32)(pp_ld_u16(((m + 1580 /*Model.sound_flags*/) + (u32)(k) * 2u)))) != 0)))
                                    {
                                        for ((l = (s16)(((s16)((((s32)(k)) + 1))))); (((s32)(l)) < 4); (l++))
                                            {
                                                if ((((s32)(pp_ld_u16(((m + 1580 /*Model.sound_flags*/) + (u32)(k) * 2u)))) == ((s32)(pp_ld_u16(((m + 1580 /*Model.sound_flags*/) + (u32)(l) * 2u))))))
                                                    {
                                                        ({ u32 _t7 = ((_fp + 0) + (u32)(k) * 2u); s16 _o = pp_ld_s16(_t7); s16 _n = (s16)(_o + 1); pp_st_s16(_t7, _n); _o; });
                                                    }
                                            }
                                    }
                                if ((((s32)(pp_ld_s16(((_fp + 0) + (u32)(k) * 2u)))) >= ((s32)(pp_ld_s16(((_fp + 0) + (u32)(high_index) * 2u))))))
                                    {
                                        (high_index = (s16)(k));
                                        (snd_flags = (u16)(pp_ld_u16(((m + 1580 /*Model.sound_flags*/) + (u32)(k) * 2u))));
                                    }
                            }
                        pp_st_u8((gc + 858 /*CarData.in_tunnel*/), ((u8)((((((s32)(snd_flags)) & 256)) >> 8))));
                        if ((pp_ld_f32((m + 980 /*Model.crashflag*/)) != 0x0.0p+0f))
                            {
                                ({ u32 _t8 = (m + 2004 /*Model.appearance*/); pp_st_u32(_t8, (u32)((u32)pp_ld_u32(_t8) | (u32)(((u32)(4096))))); });
                            }
                        else
                            {
                                ({ u32 _t9 = (m + 2004 /*Model.appearance*/); pp_st_u32(_t9, (u32)((u32)pp_ld_u32(_t9) & (u32)(((u32)((~4096)))))); });
                            }
                        if (((pp_ld_f32((m + 1008 /*Model.magvel*/)) > 0x1.4000000000000p+4f) && (pp_ld_f32((((m + 192 /*Model.bodyforce*/) + (u32)(0) * 12u) + (u32)(1) * 4u)) != 0x0.0p+0f)))
                            {
                                ({ u32 _t10 = (m + 2004 /*Model.appearance*/); pp_st_u32(_t10, (u32)((u32)pp_ld_u32(_t10) | (u32)(((u32)(128))))); });
                            }
                        else
                            {
                                ({ u32 _t11 = (m + 2004 /*Model.appearance*/); pp_st_u32(_t11, (u32)((u32)pp_ld_u32(_t11) & (u32)(((u32)((~128)))))); });
                            }
                        if (((pp_ld_f32((m + 1008 /*Model.magvel*/)) > 0x1.4000000000000p+4f) && (pp_ld_f32((((m + 192 /*Model.bodyforce*/) + (u32)(2) * 12u) + (u32)(1) * 4u)) != 0x0.0p+0f)))
                            {
                                ({ u32 _t12 = (m + 2004 /*Model.appearance*/); pp_st_u32(_t12, (u32)((u32)pp_ld_u32(_t12) | (u32)(((u32)(16384))))); });
                            }
                        else
                            {
                                ({ u32 _t13 = (m + 2004 /*Model.appearance*/); pp_st_u32(_t13, (u32)((u32)pp_ld_u32(_t13) & (u32)(((u32)((~16384)))))); });
                            }
                        if (((pp_ld_f32((m + 1008 /*Model.magvel*/)) > 0x1.4000000000000p+4f) && (pp_ld_f32((((m + 192 /*Model.bodyforce*/) + (u32)(1) * 12u) + (u32)(1) * 4u)) != 0x0.0p+0f)))
                            {
                                ({ u32 _t14 = (m + 2004 /*Model.appearance*/); pp_st_u32(_t14, (u32)((u32)pp_ld_u32(_t14) | (u32)(((u32)(256))))); });
                            }
                        else
                            {
                                ({ u32 _t15 = (m + 2004 /*Model.appearance*/); pp_st_u32(_t15, (u32)((u32)pp_ld_u32(_t15) & (u32)(((u32)((~256)))))); });
                            }
                        if (((pp_ld_f32((m + 1008 /*Model.magvel*/)) > 0x1.4000000000000p+4f) && (pp_ld_f32((((m + 192 /*Model.bodyforce*/) + (u32)(3) * 12u) + (u32)(1) * 4u)) != 0x0.0p+0f)))
                            {
                                ({ u32 _t16 = (m + 2004 /*Model.appearance*/); pp_st_u32(_t16, (u32)((u32)pp_ld_u32(_t16) | (u32)(((u32)(8192))))); });
                            }
                        else
                            {
                                ({ u32 _t17 = (m + 2004 /*Model.appearance*/); pp_st_u32(_t17, (u32)((u32)pp_ld_u32(_t17) & (u32)(((u32)((~8192)))))); });
                            }
                        if ((((s32)(pp_ld_s8((m + 1602 /*Model.thumpflag*/)))) > 2))
                            {
                                ({ u32 _t18 = (m + 2004 /*Model.appearance*/); pp_st_u32(_t18, (u32)((u32)pp_ld_u32(_t18) | (u32)(((u32)(2048))))); });
                            }
                        else
                            if ((((s32)(pp_ld_s8((m + 1602 /*Model.thumpflag*/)))) == 0))
                                {
                                    ({ u32 _t19 = (m + 2004 /*Model.appearance*/); pp_st_u32(_t19, (u32)((u32)pp_ld_u32(_t19) & (u32)(((u32)((~2048)))))); });
                                }
                        if ((((s32)(pp_ld_s8((gc + 777 /*CarData.collidable*/)))) && (!pp_ld_s8((m + 2027 /*Model.collidable*/)))))
                            {
                                ({ u32 _t20 = (m + 2004 /*Model.appearance*/); pp_st_u32(_t20, (u32)((u32)pp_ld_u32(_t20) & (u32)(((u32)((~8)))))); });
                            }
                        else
                            if (((!pp_ld_s8((gc + 777 /*CarData.collidable*/))) && ((s32)(pp_ld_s8((m + 2027 /*Model.collidable*/))))))
                                {
                                    ({ u32 _t21 = (m + 2004 /*Model.appearance*/); pp_st_u32(_t21, (u32)((u32)pp_ld_u32(_t21) | (u32)(((u32)(8))))); });
                                }
                        pp_call_v(0x800E7FA0u, "i", "func_800E7FA0", 1, pp_ai((u32)(i)));
                        pp_st_f32(((gc + 164 /*CarData.V*/) + (u32)(0) * 4u), pp_ld_f32(((m + 64 /*Model.V*/) + (u32)(0) * 4u)));
                        pp_st_f32(((gc + 164 /*CarData.V*/) + (u32)(1) * 4u), pp_ld_f32(((m + 64 /*Model.V*/) + (u32)(1) * 4u)));
                        pp_st_f32(((gc + 164 /*CarData.V*/) + (u32)(2) * 4u), pp_ld_f32(((m + 64 /*Model.V*/) + (u32)(2) * 4u)));
                        pp_st_s16((gc + 248 /*CarData.mph*/), pp_ld_s16((m + 1880 /*Model.mph*/)));
                    }
                pp_st_u32((gc + 232 /*CarData.appearance*/), pp_ld_u32((m + 2004 /*Model.appearance*/)));
                ({ u32 _t22 = (m + 2004 /*Model.appearance*/); pp_st_u32(_t22, (u32)((u32)pp_ld_u32(_t22) & (u32)(((u32)((~1048576)))))); });
                pp_st_s8((gc + 776 /*CarData.f308*/), pp_ld_s8((m + 2026 /*Model.f7EA*/)));
                pp_st_s8((gc + 777 /*CarData.collidable*/), pp_ld_s8((m + 2027 /*Model.collidable*/)));
                if (((((s32)(pp_ld_s8((gc + 777 /*CarData.collidable*/)))) == 0) && (pp_ld_f32((gc + 780 /*CarData.collide_time*/)) == 0x0.0p+0f)))
                    {
                        pp_st_s8((gc + 785 /*CarData.collide_count*/), ((s8)((-1))));
                        pp_st_s8((gc + 784 /*CarData.collide_state*/), ((s8)((-1))));
                        pp_st_f32((gc + 780 /*CarData.collide_time*/), pp_ld_f32((m + 1812 /*Model.f714*/)));
                    }
                if ((((s32)(pp_ld_s8((gc + 777 /*CarData.collidable*/)))) == 1))
                    {
                        pp_st_f32((gc + 780 /*CarData.collide_time*/), 0x0.0p+0f);
                    }
                pp_st_s8((gc + 236 /*CarData.data_valid*/), pp_ld_s8((m + 2013 /*Model.data_valid*/)));
            }
        pp_call_v(0x80007080u, "i", "osStartThread", 1, pp_ai((u32)(((u32)(0x80034840u)))));
    }
}

PPRet pp_thunk_func_800E847C(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800E847C();
    return r;
}
const PPPortInfo pp_info_func_800E847C = { "func_800E847C", 0x800E847Cu, "", 'v', 32, pp_thunk_func_800E847C, 'g' };

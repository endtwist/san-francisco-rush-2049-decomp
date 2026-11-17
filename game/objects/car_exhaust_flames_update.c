/*
 * car_exhaust_flames_update — per-frame update of three models attached to a car.
 *
 * idx is the car slot, hidden hides the three scene nodes (car model table at
 * 0x80139320, 64 bytes per car; ids +4, +8, +12) and returns. Otherwise it
 * shows them, gives them a colour whose alpha is 128 for cars after the first
 * in mode 2, or the car's byte at +929 in mode 6 with flag bit 1, and copies
 * the orientation of the car's first model node to each of them with a
 * position 5.6 units behind it along the node's third row. It then sets the
 * car's scale vector (+884): 0.1, 0.1, 0.2 for a car with +900 == 3 in mode 6;
 * a random flicker around 0.25, 0.25, 0.55 when the car's s16 at +248 is
 * negative; otherwise a value that depends on the car state (+976 of the
 * 2056-byte record) and the same random flicker. The scale is applied with
 * mat3_scale. et_rand is the game's linear congruential generator
 * (0x8011735C, 1103515245 * x + 12345, bits 16 to 30).
 *
 * ROM: 0x800930A4 (2684 bytes)  car_exhaust_flames_update
 * ROM: none (C helper)  et_rand
 */
#include "pp_rt.h"

static s32 pp_et_rand(void);
void pp_car_exhaust_flames_update(s16 idx, s32 hidden);

static /* et_rand @ 0x00000000 */
s32 pp_et_rand(void)
{
    {
        pp_st_s32(0x8011735Cu, pp_ld_s32(0x8011735Cu) * 1103515245 + 12345);
        return (pp_ld_s32(0x8011735Cu) >> 16) & 32767;
    }
}

/* car_exhaust_flames_update @ 0x800930A4 */
void pp_car_exhaust_flames_update(s16 idx, s32 hidden)
{
    PP_FRAME(_fp, 32);
    {
        u32 mdl;
        u32 car;
        u32 st;
        u32 src;
        s32 big;
        f32 lim;
        f32 step;
        f32 base;
        f32 floor_;
        f32 f;
        f32 g;
        f32 h;
        pp_copy(_fp + 0, 0x8011B464u, 4u);
        if (hidden)
            {
                mdl = 0x80139320u + (u32)idx * 64u;
                pp_call_v(0x8008AE8Cu, "iii", "scene_node_hide", 3, pp_ai((u32)pp_ld_s32(mdl + 0 /*CarModels.id*/ + 1 * 4u)), pp_ai(1), pp_ai(15));
                pp_call_v(0x8008AE8Cu, "iii", "scene_node_hide", 3, pp_ai((u32)pp_ld_s32(mdl + 0 /*CarModels.id*/ + 2 * 4u)), pp_ai(1), pp_ai(15));
                pp_call_v(0x8008AE8Cu, "iii", "scene_node_hide", 3, pp_ai((u32)pp_ld_s32(mdl + 0 /*CarModels.id*/ + 3 * 4u)), pp_ai(1), pp_ai(15));
                return;
            }
        mdl = 0x80139320u + (u32)idx * 64u;
        pp_call_v(0x8008B0D8u, "iii", "scene_node_show", 3, pp_ai((u32)pp_ld_s32(mdl + 0 /*CarModels.id*/ + 1 * 4u)), pp_ai(0), pp_ai(15));
        pp_call_v(0x8008B0D8u, "iii", "scene_node_show", 3, pp_ai((u32)pp_ld_s32(mdl + 0 /*CarModels.id*/ + 2 * 4u)), pp_ai(0), pp_ai(15));
        pp_call_v(0x8008B0D8u, "iii", "scene_node_show", 3, pp_ai((u32)pp_ld_s32(mdl + 0 /*CarModels.id*/ + 3 * 4u)), pp_ai(0), pp_ai(15));
        if (pp_ld_s32(0x8014A110u) == 2 && idx > 0)
            {
                pp_st_u8(_fp + 0 + 0 /*.b*/ + 3 * 1u, 128);
            }
        else
            if (pp_ld_s32(0x8014A110u) == 6 && (pp_ld_u32(0x80152818u + (u32)idx * 952u + 908 /*Car.f38C*/) & 1))
                {
                    pp_st_u8(_fp + 0 + 0 /*.b*/ + 3 * 1u, pp_ld_u8(0x80152818u + (u32)idx * 952u + 929 /*Car.b3A1*/));
                }
        pp_st_u32(0x8012E700u + (u32)(s16)pp_ld_s32(mdl + 0 /*CarModels.id*/ + 1 * 4u) * 68u + 60 /*ModelSlot.colA*/, pp_ld_u32(_fp + 0 + 0 /*.w*/));
        pp_st_u32(0x8012E700u + (u32)(s16)pp_ld_s32(mdl + 0 /*CarModels.id*/ + 2 * 4u) * 68u + 60 /*ModelSlot.colA*/, pp_ld_u32(_fp + 0 + 0 /*.w*/));
        pp_st_u32(0x8012E700u + (u32)(s16)pp_ld_s32(mdl + 0 /*CarModels.id*/ + 3 * 4u) * 68u + 60 /*ModelSlot.colA*/, pp_ld_u32(_fp + 0 + 0 /*.w*/));
        car = 0x80152818u + (u32)idx * 952u;
        src = pp_ld_u32(0x8012E700u + (u32)(s16)pp_ld_s32(mdl + 0 /*CarModels.id*/ + 0 * 4u) * 68u + 8 /*ModelSlot.node*/);
        pp_st_f32(_fp + 4 + 0 * 4u, (pp_ld_f32(src + 0 /*Node.m*/ + 3 * 4u) + pp_ld_f32(src + 0 /*Node.m*/ + 3 * 4u)) + pp_ld_f32(src + 36 /*Node.t*/ + 0 * 4u));
        pp_st_f32(_fp + 4 + 1 * 4u, (pp_ld_f32(src + 0 /*Node.m*/ + 4 * 4u) + pp_ld_f32(src + 0 /*Node.m*/ + 4 * 4u)) + pp_ld_f32(src + 36 /*Node.t*/ + 1 * 4u));
        pp_st_f32(_fp + 4 + 2 * 4u, (pp_ld_f32(src + 0 /*Node.m*/ + 5 * 4u) + pp_ld_f32(src + 0 /*Node.m*/ + 5 * 4u)) + pp_ld_f32(src + 36 /*Node.t*/ + 2 * 4u));
        pp_st_f32(_fp + 4 + 0 * 4u, pp_ld_f32(src + 0 /*Node.m*/ + 6 * 4u) * -5.6f + pp_ld_f32(_fp + 4 + 0 * 4u));
        pp_st_f32(_fp + 4 + 1 * 4u, pp_ld_f32(src + 0 /*Node.m*/ + 7 * 4u) * -5.6f + pp_ld_f32(_fp + 4 + 1 * 4u));
        pp_st_f32(_fp + 4 + 2 * 4u, pp_ld_f32(src + 0 /*Node.m*/ + 8 * 4u) * -5.6f + pp_ld_f32(_fp + 4 + 2 * 4u));
        pp_st_u32(_fp + 16 + 0 * 4u, pp_ld_u32(0x8012E700u + (u32)(s16)pp_ld_s32(mdl + 0 /*CarModels.id*/ + 1 * 4u) * 68u + 8 /*ModelSlot.node*/));
        pp_call_v(0x8008D6B0u, "ii", "mat3_copy", 2, pp_ai(src), pp_ai(pp_ld_u32(_fp + 16 + 0 * 4u)));
        pp_st_f32(pp_ld_u32(_fp + 16 + 0 * 4u) + 36 /*Node.t*/ + 0 * 4u, pp_ld_f32(_fp + 4 + 0 * 4u));
        pp_st_f32(pp_ld_u32(_fp + 16 + 0 * 4u) + 36 /*Node.t*/ + 1 * 4u, pp_ld_f32(_fp + 4 + 1 * 4u));
        pp_st_f32(pp_ld_u32(_fp + 16 + 0 * 4u) + 36 /*Node.t*/ + 2 * 4u, pp_ld_f32(_fp + 4 + 2 * 4u));
        pp_st_u32(_fp + 16 + 1 * 4u, pp_ld_u32(0x8012E700u + (u32)(s16)pp_ld_s32(mdl + 0 /*CarModels.id*/ + 2 * 4u) * 68u + 8 /*ModelSlot.node*/));
        pp_call_v(0x8008D6B0u, "ii", "mat3_copy", 2, pp_ai(src), pp_ai(pp_ld_u32(_fp + 16 + 1 * 4u)));
        pp_st_f32(pp_ld_u32(_fp + 16 + 1 * 4u) + 36 /*Node.t*/ + 0 * 4u, pp_ld_f32(_fp + 4 + 0 * 4u));
        pp_st_f32(pp_ld_u32(_fp + 16 + 1 * 4u) + 36 /*Node.t*/ + 1 * 4u, pp_ld_f32(_fp + 4 + 1 * 4u));
        pp_st_f32(pp_ld_u32(_fp + 16 + 1 * 4u) + 36 /*Node.t*/ + 2 * 4u, pp_ld_f32(_fp + 4 + 2 * 4u));
        pp_st_u32(_fp + 16 + 2 * 4u, pp_ld_u32(0x8012E700u + (u32)(s16)pp_ld_s32(mdl + 0 /*CarModels.id*/ + 3 * 4u) * 68u + 8 /*ModelSlot.node*/));
        pp_call_v(0x8008D6B0u, "ii", "mat3_copy", 2, pp_ai(src), pp_ai(pp_ld_u32(_fp + 16 + 2 * 4u)));
        pp_st_f32(pp_ld_u32(_fp + 16 + 2 * 4u) + 36 /*Node.t*/ + 0 * 4u, pp_ld_f32(_fp + 4 + 0 * 4u));
        pp_st_f32(pp_ld_u32(_fp + 16 + 2 * 4u) + 36 /*Node.t*/ + 1 * 4u, pp_ld_f32(_fp + 4 + 1 * 4u));
        pp_st_f32(pp_ld_u32(_fp + 16 + 2 * 4u) + 36 /*Node.t*/ + 2 * 4u, pp_ld_f32(_fp + 4 + 2 * 4u));
        big = 0;
        if (pp_ld_s32(0x8014A110u) == 6 && pp_ld_s8(car + 900 /*Car.b384*/) == 3)
            {
                big = 1;
                pp_st_f32(car + 884 /*Car.scale*/ + 0 * 4u, 0.1f);
                pp_st_f32(car + 884 /*Car.scale*/ + 1 * 4u, 0.1f);
                pp_st_f32(car + 884 /*Car.scale*/ + 2 * 4u, 0.2f);
            }
        else
            if ((pp_ld_s16(car + 248 /*Car.sF8*/) >> 2) < 0)
                {
                    pp_st_f32(car + 884 /*Car.scale*/ + 0 * 4u, 0.25f - ((f32)pp_et_rand() * 0.15f) / 32768.0f);
                    pp_st_f32(car + 884 /*Car.scale*/ + 1 * 4u, 0.25f - ((f32)pp_et_rand() * 0.15f) / 32768.0f);
                    pp_st_f32(car + 884 /*Car.scale*/ + 2 * 4u, 0.55f - ((f32)pp_et_rand() * 0.1f) / 32768.0f);
                }
            else
                {
                    st = 0x8014A250u + (u32)idx * 2056u;
                    if (pp_ld_f32(st + 976 /*CarState.f3D0*/) < 0.1f)
                        {
                            if (pp_ld_f32(car + 884 /*Car.scale*/ + 0 * 4u) < 0.28f)
                                {
                                    pp_st_f32(car + 884 /*Car.scale*/ + 0 * 4u, 0.25f - ((f32)pp_et_rand() * 0.15f) / 32768.0f);
                                }
                            else
                                {
                                    ({ u32 _t1 = car + 884 /*Car.scale*/ + 0 * 4u; pp_st_f32(_t1, pp_ld_f32(_t1) - (((f32)pp_et_rand() * 0.025f) / 32768.0f + 0.01f)); });
                                    if (pp_ld_f32(car + 884 /*Car.scale*/ + 0 * 4u) < 0.2f)
                                        pp_st_f32(car + 884 /*Car.scale*/ + 0 * 4u, 0.2f);
                                }
                            if (pp_ld_f32(car + 884 /*Car.scale*/ + 1 * 4u) < 0.28f)
                                {
                                    pp_st_f32(car + 884 /*Car.scale*/ + 1 * 4u, 0.25f - ((f32)pp_et_rand() * 0.15f) / 32768.0f);
                                }
                            else
                                {
                                    ({ u32 _t2 = car + 884 /*Car.scale*/ + 1 * 4u; pp_st_f32(_t2, pp_ld_f32(_t2) - (((f32)pp_et_rand() * 0.025f) / 32768.0f + 0.01f)); });
                                    if (pp_ld_f32(car + 884 /*Car.scale*/ + 1 * 4u) < 0.2f)
                                        pp_st_f32(car + 884 /*Car.scale*/ + 1 * 4u, 0.2f);
                                }
                            if (pp_ld_f32(car + 884 /*Car.scale*/ + 2 * 4u) < 0.58f)
                                {
                                    pp_st_f32(car + 884 /*Car.scale*/ + 2 * 4u, 0.55f - ((f32)pp_et_rand() * 0.1f) / 32768.0f);
                                }
                            else
                                {
                                    ({ u32 _t3 = car + 884 /*Car.scale*/ + 2 * 4u; pp_st_f32(_t3, pp_ld_f32(_t3) - (((f32)pp_et_rand() * 0.025f) / 32768.0f + 0.01f)); });
                                    if (pp_ld_f32(car + 884 /*Car.scale*/ + 2 * 4u) < 0.5f)
                                        pp_st_f32(car + 884 /*Car.scale*/ + 2 * 4u, 0.5f);
                                }
                        }
                    else
                        {
                            f = ((f32)pp_ld_s16(st + 2000 /*CarState.s7D0*/) * 1.35f) / 1.0e4f + 0.2f;
                            if (f > 1.0f)
                                f = 1.0f;
                            pp_st_f32(car + 884 /*Car.scale*/ + 0 * 4u, f - ((f32)pp_et_rand() * 0.15f) / 32768.0f);
                            pp_st_f32(car + 884 /*Car.scale*/ + 1 * 4u, f - ((f32)pp_et_rand() * 0.15f) / 32768.0f);
                            f = (f32)pp_ld_s16(st + 2000 /*CarState.s7D0*/) / 1.0e4f + 0.5f;
                            if (f > 1.0f)
                                f = 1.0f;
                            pp_st_f32(car + 884 /*Car.scale*/ + 2 * 4u, f - ((f32)pp_et_rand() * 0.1f) / 32768.0f);
                        }
                }
        ({ u32 _t4 = pp_ld_u32(_fp + 16 + 0 * 4u) + 0 /*Node.m*/ + 6 * 4u; pp_st_f32(_t4, pp_ld_f32(_t4) * pp_ld_f32(car + 884 /*Car.scale*/ + 0 * 4u)); });
        ({ u32 _t5 = pp_ld_u32(_fp + 16 + 0 * 4u) + 0 /*Node.m*/ + 7 * 4u; pp_st_f32(_t5, pp_ld_f32(_t5) * pp_ld_f32(car + 884 /*Car.scale*/ + 0 * 4u)); });
        ({ u32 _t6 = pp_ld_u32(_fp + 16 + 0 * 4u) + 0 /*Node.m*/ + 8 * 4u; pp_st_f32(_t6, pp_ld_f32(_t6) * pp_ld_f32(car + 884 /*Car.scale*/ + 0 * 4u)); });
        ({ u32 _t7 = pp_ld_u32(_fp + 16 + 1 * 4u) + 0 /*Node.m*/ + 6 * 4u; pp_st_f32(_t7, pp_ld_f32(_t7) * pp_ld_f32(car + 884 /*Car.scale*/ + 1 * 4u)); });
        ({ u32 _t8 = pp_ld_u32(_fp + 16 + 1 * 4u) + 0 /*Node.m*/ + 7 * 4u; pp_st_f32(_t8, pp_ld_f32(_t8) * pp_ld_f32(car + 884 /*Car.scale*/ + 1 * 4u)); });
        ({ u32 _t9 = pp_ld_u32(_fp + 16 + 1 * 4u) + 0 /*Node.m*/ + 8 * 4u; pp_st_f32(_t9, pp_ld_f32(_t9) * pp_ld_f32(car + 884 /*Car.scale*/ + 1 * 4u)); });
        if (big)
            {
                pp_call_v(0x8008B32Cu, "iif", "mat3_scale", 3, pp_ai(pp_ld_u32(_fp + 16 + 2 * 4u)), pp_ai(pp_ld_u32(_fp + 16 + 2 * 4u)), pp_af(pp_ld_f32(car + 884 /*Car.scale*/ + 2 * 4u)));
            }
        else
            {
                ({ u32 _t10 = pp_ld_u32(_fp + 16 + 2 * 4u) + 0 /*Node.m*/ + 0 * 4u; pp_st_f32(_t10, pp_ld_f32(_t10) * pp_ld_f32(car + 884 /*Car.scale*/ + 2 * 4u)); });
                ({ u32 _t11 = pp_ld_u32(_fp + 16 + 2 * 4u) + 0 /*Node.m*/ + 1 * 4u; pp_st_f32(_t11, pp_ld_f32(_t11) * pp_ld_f32(car + 884 /*Car.scale*/ + 2 * 4u)); });
                ({ u32 _t12 = pp_ld_u32(_fp + 16 + 2 * 4u) + 0 /*Node.m*/ + 2 * 4u; pp_st_f32(_t12, pp_ld_f32(_t12) * pp_ld_f32(car + 884 /*Car.scale*/ + 2 * 4u)); });
                ({ u32 _t13 = pp_ld_u32(_fp + 16 + 2 * 4u) + 0 /*Node.m*/ + 3 * 4u; pp_st_f32(_t13, pp_ld_f32(_t13) * pp_ld_f32(car + 884 /*Car.scale*/ + 2 * 4u)); });
                ({ u32 _t14 = pp_ld_u32(_fp + 16 + 2 * 4u) + 0 /*Node.m*/ + 4 * 4u; pp_st_f32(_t14, pp_ld_f32(_t14) * pp_ld_f32(car + 884 /*Car.scale*/ + 2 * 4u)); });
                ({ u32 _t15 = pp_ld_u32(_fp + 16 + 2 * 4u) + 0 /*Node.m*/ + 5 * 4u; pp_st_f32(_t15, pp_ld_f32(_t15) * pp_ld_f32(car + 884 /*Car.scale*/ + 2 * 4u)); });
            }
        if (pp_ld_s32(0x8014A110u) == 6 && pp_ld_s16(0x8014A250u + (u32)idx * 2056u + 1732 /*CarState.s6C4*/) >= 0)
            {
                ({ u32 _t16 = 0x8012E700u + (u32)pp_ld_s32(mdl + 0 /*CarModels.id*/ + 1 * 4u) * 68u + 0 /*ModelSlot.flags*/; pp_st_u32(_t16, pp_ld_u32(_t16) | 2147483648u); });
                ({ u32 _t17 = 0x8012E700u + (u32)pp_ld_s32(mdl + 0 /*CarModels.id*/ + 2 * 4u) * 68u + 0 /*ModelSlot.flags*/; pp_st_u32(_t17, pp_ld_u32(_t17) | 2147483648u); });
                ({ u32 _t18 = 0x8012E700u + (u32)pp_ld_s32(mdl + 0 /*CarModels.id*/ + 3 * 4u) * 68u + 0 /*ModelSlot.flags*/; pp_st_u32(_t18, pp_ld_u32(_t18) | 2147483648u); });
            }
        else
            if (pp_ld_s8(0x80140418u) != 0 || (pp_ld_u32(car + 232 /*Car.flagsE8*/) & 8))
                {
                    ({ u32 _t19 = 0x8012E700u + (u32)pp_ld_s32(mdl + 0 /*CarModels.id*/ + 1 * 4u) * 68u + 0 /*ModelSlot.flags*/; pp_st_u32(_t19, pp_ld_u32(_t19) ^ 2147483648u); });
                    ({ u32 _t20 = 0x8012E700u + (u32)pp_ld_s32(mdl + 0 /*CarModels.id*/ + 2 * 4u) * 68u + 0 /*ModelSlot.flags*/; pp_st_u32(_t20, pp_ld_u32(_t20) ^ 2147483648u); });
                    ({ u32 _t21 = 0x8012E700u + (u32)pp_ld_s32(mdl + 0 /*CarModels.id*/ + 3 * 4u) * 68u + 0 /*ModelSlot.flags*/; pp_st_u32(_t21, pp_ld_u32(_t21) ^ 2147483648u); });
                }
            else
                {
                    ({ u32 _t22 = 0x8012E700u + (u32)pp_ld_s32(mdl + 0 /*CarModels.id*/ + 1 * 4u) * 68u + 0 /*ModelSlot.flags*/; pp_st_u32(_t22, pp_ld_u32(_t22) & 2147483647); });
                    ({ u32 _t23 = 0x8012E700u + (u32)pp_ld_s32(mdl + 0 /*CarModels.id*/ + 2 * 4u) * 68u + 0 /*ModelSlot.flags*/; pp_st_u32(_t23, pp_ld_u32(_t23) & 2147483647); });
                    ({ u32 _t24 = 0x8012E700u + (u32)pp_ld_s32(mdl + 0 /*CarModels.id*/ + 3 * 4u) * 68u + 0 /*ModelSlot.flags*/; pp_st_u32(_t24, pp_ld_u32(_t24) & 2147483647); });
                }
    }
}

PPRet pp_thunk_car_exhaust_flames_update(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_car_exhaust_flames_update((s16)a[0].v.i, (s32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_car_exhaust_flames_update = { "car_exhaust_flames_update", 0x800930A4u, "ii", 'v', 32, pp_thunk_car_exhaust_flames_update, 'g' };

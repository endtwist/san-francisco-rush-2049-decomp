/* wave-2 port (tools/port2/world/gen.py; transform port.py 1.1 (d2313233b2)).
 *   function : func_800DA2C0   ROM addr : 0x800DA2C0   size: 2316 bytes
 *   source   : cloud/work/frontier/w10e/func_800DA2C0/best.c (NOT byte-matched; accepted on ROM-vs-C oracle identity)
 * Hand fixes go in gamecore/wave2/world/overrides/func_800DA2C0.c. */
#include "pp_rt.h"

void pp_func_800DA2C0(void);

/* NOTE: string "BUTTON": 4 copies in the image; the retail code of func_800DA2C0 addresses 0x80121058 */

/* NOTE: string "BUTTON_SELECT": 4 copies in the image; the retail code of func_800DA2C0 addresses 0x80121048 */

/* func_800DA2C0 @ 0x800DA2C0: mechanically ported by port.py */
void pp_func_800DA2C0(void)
{
    PP_FRAME(_fp, 48);
    {
        f32 gap;
        s8 flag;
        s32 i;
        s32 j;
        s32 n;
        s32 name;
        s32 yi;
        f32 y;
        f32 sel_y;
        f32 speed;
        (flag = (s8)(((s8)(1))));
        pp_copy((_fp + 44), 0x80116DB0u, 4u);
        if ((pp_ld_s32(0x80116D0Cu) == 0))
            return;
        (n = (s32)(0));
        for ((j = (s32)(0)); (j < ((s32)(pp_ld_s16(0x80116D9Cu)))); (j++))
            {
                if ((pp_ld_s32((0x80116D14u + (u32)(j) * 4u)) != 0))
                    (n++);
            }
        pp_call_i(0x80007C68u, "iii", "memcpy", 3, pp_ai((u32)(((u32)((_fp + 16))))), pp_ai((u32)(((u32)(((0x8011650Cu + (u32)(28) * 64u) + 48 /*.pos*/))))), pp_ai((u32)(((u32)(12)))));
        ({ u32 _t1 = ((0x8011650Cu + (u32)(28) * 64u) + 8 /*.ang*/); pp_st_f32(_t1, (f32)((f32)pp_ld_f32(_t1) + (f32)((0x1.921fb60000000p+2f * pp_ld_f32(0x8002EB94u))))); });
        if ((0x1.921fb60000000p+2f < pp_ld_f32(((0x8011650Cu + (u32)(28) * 64u) + 8 /*.ang*/))))
            ({ u32 _t2 = ((0x8011650Cu + (u32)(28) * 64u) + 8 /*.ang*/); pp_st_f32(_t2, (f32)((f32)pp_ld_f32(_t2) - (f32)(0x1.921fb60000000p+2f))); });
        pp_call_i(0x80007C68u, "iii", "memcpy", 3, pp_ai((u32)(((u32)(((0x8011650Cu + (u32)(28) * 64u) + 12 /*.mat*/))))), pp_ai((u32)(((u32)(0x8011418Cu)))), pp_ai((u32)(((u32)(36)))));
        pp_st_f32((((0x8011650Cu + (u32)(28) * 64u) + 48 /*.pos*/) + (u32)(0) * 4u), (-0x1.4000000000000p+7f));
        pp_st_f32((((0x8011650Cu + (u32)(28) * 64u) + 48 /*.pos*/) + (u32)(2) * 4u), 0x1.c200000000000p+7f);
        (sel_y = (f32)((0x1.2c00000000000p+6f - ((((f32)(n)) * 0x1.4a00000000000p+7f) / ((f32)(((((s32)(pp_ld_s16(0x80149D9Cu))) - 1))))))));
        pp_st_f32((((0x8011650Cu + (u32)(28) * 64u) + 48 /*.pos*/) + (u32)(1) * 4u), sel_y);
        if ((pp_ld_s32(0x80116D10u) == 0))
            {
                (y = (f32)(pp_ld_f32((((0x8011650Cu + (u32)(28) * 64u) + 48 /*.pos*/) + (u32)(1) * 4u))));
                (speed = (f32)(pp_ld_f32(0x8015273Cu)));
                if ((speed < ((fabsf((y - pp_ld_f32(((_fp + 16) + (u32)(1) * 4u)))) * 0x1.e000000000000p+5f) / 0x1.4000000000000p+3f)))
                    {
                        (speed = (f32)(((fabsf((y - pp_ld_f32(((_fp + 16) + (u32)(1) * 4u)))) * 0x1.e000000000000p+5f) / 0x1.4000000000000p+3f)));
                        if ((!((speed < 0x1.0e00000000000p+9f))))
                            (speed = (f32)(0x1.0e00000000000p+9f));
                        if ((!((0x1.6800000000000p+7f < speed))))
                            (speed = (f32)(0x1.6800000000000p+7f));
                    }
                if (((pp_ld_f32(((_fp + 16) + (u32)(1) * 4u)) + (speed * pp_ld_f32(0x8002EB94u))) < y))
                    {
                        pp_st_f32((((0x8011650Cu + (u32)(28) * 64u) + 48 /*.pos*/) + (u32)(1) * 4u), (pp_ld_f32(((_fp + 16) + (u32)(1) * 4u)) + (speed * pp_ld_f32(0x8002EB94u))));
                        pp_st_f32(0x8015273Cu, speed);
                    }
                else
                    if ((y < (pp_ld_f32(((_fp + 16) + (u32)(1) * 4u)) - (speed * pp_ld_f32(0x8002EB94u)))))
                        {
                            pp_st_f32((((0x8011650Cu + (u32)(28) * 64u) + 48 /*.pos*/) + (u32)(1) * 4u), (pp_ld_f32(((_fp + 16) + (u32)(1) * 4u)) - (speed * pp_ld_f32(0x8002EB94u))));
                            pp_st_f32(0x8015273Cu, speed);
                        }
                    else
                        {
                            pp_st_f32(0x8015273Cu, 0x1.6800000000000p+7f);
                        }
            }
        pp_call_v(0x800B5940u, "fi", "func_800B5940", 2, pp_af(pp_ld_f32(((0x8011650Cu + (u32)(28) * 64u) + 8 /*.ang*/))), pp_ai((u32)(((0x8011650Cu + (u32)(28) * 64u) + 12 /*.mat*/))));
        pp_call_v(0x800B5898u, "fi", "func_800B5898", 2, pp_af(0x1.921fb60000000p+0f), pp_ai((u32)(((0x8011650Cu + (u32)(28) * 64u) + 12 /*.mat*/))));
        pp_call_v(0x8008B32Cu, "iif", "func_8008B32C", 3, pp_ai((u32)(((0x8011650Cu + (u32)(28) * 64u) + 12 /*.mat*/))), pp_ai((u32)(((0x8011650Cu + (u32)(28) * 64u) + 12 /*.mat*/))), pp_af(0x1.99999a0000000p-2f));
        (yi = (s32)(pp_f2i_s32(((sel_y * 0x1.547ae20000000p+0f) + ((f32)((n * 40)))))));
        for ((i = (s32)(0)); (i < 14); (i++))
            {
                if ((i == ((s32)(pp_ld_s16(0x80116D9Cu)))))
                    {
                        if ((pp_ld_f32(((0x8011650Cu + (u32)(i) * 64u) + 8 /*.ang*/)) < 0x1.921fb60000000p+1f))
                            ({ u32 _t3 = ((0x8011650Cu + (u32)(i) * 64u) + 8 /*.ang*/); pp_st_f32(_t3, (f32)((f32)pp_ld_f32(_t3) + (f32)((0x1.921fb60000000p+3f * pp_ld_f32(0x8002EB94u))))); });
                        if ((0x1.921fb60000000p+1f < pp_ld_f32(((0x8011650Cu + (u32)(i) * 64u) + 8 /*.ang*/))))
                            pp_st_f32(((0x8011650Cu + (u32)(i) * 64u) + 8 /*.ang*/), 0x1.921fb60000000p+1f);
                        if ((pp_ld_s32(0x80116D10u) != 0))
                            pp_st_f32(((0x8011650Cu + (u32)(i) * 64u) + 8 /*.ang*/), 0x1.921fb60000000p+1f);
                    }
                else
                    {
                        if ((0x0.0p+0f < pp_ld_f32(((0x8011650Cu + (u32)(i) * 64u) + 8 /*.ang*/))))
                            ({ u32 _t4 = ((0x8011650Cu + (u32)(i) * 64u) + 8 /*.ang*/); pp_st_f32(_t4, (f32)((f32)pp_ld_f32(_t4) - (f32)((0x1.921fb60000000p+3f * pp_ld_f32(0x8002EB94u))))); });
                        if ((pp_ld_f32(((0x8011650Cu + (u32)(i) * 64u) + 8 /*.ang*/)) < 0x0.0p+0f))
                            pp_st_f32(((0x8011650Cu + (u32)(i) * 64u) + 8 /*.ang*/), 0x0.0p+0f);
                        if ((pp_ld_s32(0x80116D10u) != 0))
                            pp_st_f32(((0x8011650Cu + (u32)(i) * 64u) + 8 /*.ang*/), 0x0.0p+0f);
                    }
                pp_st_f32(((0x8011650Cu + (u32)((i + 14)) * 64u) + 8 /*.ang*/), pp_ld_f32(((0x8011650Cu + (u32)(i) * 64u) + 8 /*.ang*/)));
                pp_call_i(0x80007C68u, "iii", "memcpy", 3, pp_ai((u32)(((u32)(((0x8011650Cu + (u32)(i) * 64u) + 12 /*.mat*/))))), pp_ai((u32)(((u32)(0x8011418Cu)))), pp_ai((u32)(((u32)(36)))));
                pp_call_i(0x80007C68u, "iii", "memcpy", 3, pp_ai((u32)(((u32)(((0x8011650Cu + (u32)((i + 14)) * 64u) + 12 /*.mat*/))))), pp_ai((u32)(((u32)(0x8011418Cu)))), pp_ai((u32)(((u32)(36)))));
                pp_call_i(0x80007C68u, "iii", "memcpy", 3, pp_ai((u32)(((u32)((_fp + 16))))), pp_ai((u32)(((u32)(((0x8011650Cu + (u32)(i) * 64u) + 48 /*.pos*/))))), pp_ai((u32)(((u32)(12)))));
                pp_st_f32((((0x8011650Cu + (u32)(i) * 64u) + 48 /*.pos*/) + (u32)(0) * 4u), (-0x1.6800000000000p+6f));
                pp_st_f32((((0x8011650Cu + (u32)(i) * 64u) + 48 /*.pos*/) + (u32)(1) * 4u), ((f32)(yi)));
                pp_st_f32((((0x8011650Cu + (u32)(i) * 64u) + 48 /*.pos*/) + (u32)(2) * 4u), 0x1.2c00000000000p+8f);
                if ((pp_ld_s32(0x80116D10u) == 0))
                    {
                        (speed = (f32)(pp_ld_f32(0x80152740u)));
                        if ((speed < ((fabsf((pp_ld_f32((((0x8011650Cu + (u32)(i) * 64u) + 48 /*.pos*/) + (u32)(1) * 4u)) - pp_ld_f32(((_fp + 16) + (u32)(1) * 4u)))) * 0x1.e000000000000p+5f) / 0x1.4000000000000p+3f)))
                            {
                                (speed = (f32)(((fabsf((pp_ld_f32((((0x8011650Cu + (u32)(i) * 64u) + 48 /*.pos*/) + (u32)(1) * 4u)) - pp_ld_f32(((_fp + 16) + (u32)(1) * 4u)))) * 0x1.e000000000000p+5f) / 0x1.4000000000000p+3f)));
                                if ((!((speed < 0x1.0e00000000000p+9f))))
                                    (speed = (f32)(0x1.0e00000000000p+9f));
                            }
                        if (((pp_ld_f32(((_fp + 16) + (u32)(1) * 4u)) + (speed * pp_ld_f32(0x8002EB94u))) < pp_ld_f32((((0x8011650Cu + (u32)(i) * 64u) + 48 /*.pos*/) + (u32)(1) * 4u))))
                            {
                                (flag = (s8)(((s8)(0))));
                                pp_st_f32((((0x8011650Cu + (u32)(i) * 64u) + 48 /*.pos*/) + (u32)(1) * 4u), (pp_ld_f32(((_fp + 16) + (u32)(1) * 4u)) + (speed * pp_ld_f32(0x8002EB94u))));
                            }
                        else
                            if ((pp_ld_f32((((0x8011650Cu + (u32)(i) * 64u) + 48 /*.pos*/) + (u32)(1) * 4u)) < (pp_ld_f32(((_fp + 16) + (u32)(1) * 4u)) - (speed * pp_ld_f32(0x8002EB94u)))))
                                {
                                    (flag = (s8)(((s8)(0))));
                                    pp_st_f32((((0x8011650Cu + (u32)(i) * 64u) + 48 /*.pos*/) + (u32)(1) * 4u), (pp_ld_f32(((_fp + 16) + (u32)(1) * 4u)) - (speed * pp_ld_f32(0x8002EB94u))));
                                }
                        pp_st_f32(0x80152740u, speed);
                    }
                pp_st_f32((((0x8011650Cu + (u32)((i + 14)) * 64u) + 48 /*.pos*/) + (u32)(0) * 4u), 0x1.2c00000000000p+7f);
                pp_st_f32((((0x8011650Cu + (u32)((i + 14)) * 64u) + 48 /*.pos*/) + (u32)(1) * 4u), ((pp_ld_f32((((0x8011650Cu + (u32)(i) * 64u) + 48 /*.pos*/) + (u32)(1) * 4u)) * 0x1.f000000000000p+4f) / 0x1.e000000000000p+4f));
                pp_st_f32((((0x8011650Cu + (u32)((i + 14)) * 64u) + 48 /*.pos*/) + (u32)(2) * 4u), 0x1.3600000000000p+8f);
                pp_call_v(0x800B5898u, "fi", "func_800B5898", 2, pp_af((pp_ld_f32(((0x8011650Cu + (u32)(i) * 64u) + 8 /*.ang*/)) - 0x1.921fb60000000p+0f)), pp_ai((u32)(((0x8011650Cu + (u32)(i) * 64u) + 12 /*.mat*/))));
                pp_call_v(0x800B5898u, "fi", "func_800B5898", 2, pp_af((pp_ld_f32(((0x8011650Cu + (u32)((i + 14)) * 64u) + 8 /*.ang*/)) - 0x1.921fb60000000p+0f)), pp_ai((u32)(((0x8011650Cu + (u32)((i + 14)) * 64u) + 12 /*.mat*/))));
                if ((0x1.921fb60000000p+0f < pp_ld_f32(((0x8011650Cu + (u32)(i) * 64u) + 8 /*.ang*/))))
                    (name = (s32)(((s32)pp_call_i(0x800B24ECu, "iiiii", "func_800B24EC", 5, pp_ai((u32)(0x80121048u)), pp_ai((u32)((_fp + 40))), pp_ai((u32)(0)), pp_ai((u32)(((s32)(((s8)(((((s32)(pp_ld_u8(0x80140BDCu))) - 1)))))))), pp_ai((u32)(1))))));
                else
                    (name = (s32)(((s32)pp_call_i(0x800B24ECu, "iiiii", "func_800B24EC", 5, pp_ai((u32)(0x80121058u)), pp_ai((u32)((_fp + 40))), pp_ai((u32)(0)), pp_ai((u32)(((s32)(((s8)(((((s32)(pp_ld_u8(0x80140BDCu))) - 1)))))))), pp_ai((u32)(1))))));
                pp_call_v(0x8008D870u, "iii", "func_8008D870", 3, pp_ai((u32)(((s16)(pp_ld_s32(((0x8011650Cu + (u32)(i) * 64u) + 4 /*.handle*/)))))), pp_ai((u32)(name)), pp_ai((u32)((-1))));
                pp_call_v(0x8008D870u, "iii", "func_8008D870", 3, pp_ai((u32)(((s16)(pp_ld_s32(((0x8011650Cu + (u32)((i + 14)) * 64u) + 4 /*.handle*/)))))), pp_ai((u32)(name)), pp_ai((u32)((-1))));
                if (((0x1.1800000000000p+7f < pp_ld_f32((((0x8011650Cu + (u32)(i) * 64u) + 48 /*.pos*/) + (u32)(1) * 4u))) || (pp_ld_f32((((0x8011650Cu + (u32)(i) * 64u) + 48 /*.pos*/) + (u32)(1) * 4u)) < (-0x1.4000000000000p+7f))))
                    pp_st_u8(((0x8011650Cu + (u32)(i) * 64u) + 60 /*.alpha*/), ((u8)(0)));
                else
                    if ((0x1.9000000000000p+6f < pp_ld_f32((((0x8011650Cu + (u32)(i) * 64u) + 48 /*.pos*/) + (u32)(1) * 4u))))
                        pp_st_u8(((0x8011650Cu + (u32)(i) * 64u) + 60 /*.alpha*/), pp_f2i_u8((0x1.fe00000000000p+7f - ((((pp_ld_f32((((0x8011650Cu + (u32)(i) * 64u) + 48 /*.pos*/) + (u32)(1) * 4u)) - 0x1.9000000000000p+6f)) * 0x1.fe00000000000p+7f) / 0x1.4000000000000p+5f))));
                    else
                        if ((pp_ld_f32((((0x8011650Cu + (u32)(i) * 64u) + 48 /*.pos*/) + (u32)(1) * 4u)) < (-0x1.e000000000000p+6f)))
                            pp_st_u8(((0x8011650Cu + (u32)(i) * 64u) + 60 /*.alpha*/), pp_f2i_u8((0x1.fe00000000000p+7f - (((((-0x1.e000000000000p+6f) - pp_ld_f32((((0x8011650Cu + (u32)(i) * 64u) + 48 /*.pos*/) + (u32)(1) * 4u)))) * 0x1.fe00000000000p+7f) / 0x1.4000000000000p+5f))));
                        else
                            pp_st_u8(((0x8011650Cu + (u32)(i) * 64u) + 60 /*.alpha*/), ((u8)(255)));
                pp_st_u8(((_fp + 44) + 3 /*.a*/), pp_ld_u8(((0x8011650Cu + (u32)(i) * 64u) + 60 /*.alpha*/)));
                pp_st_u8(((0x8011650Cu + (u32)((i + 14)) * 64u) + 60 /*.alpha*/), pp_ld_u8(((_fp + 44) + 3 /*.a*/)));
                pp_copy(((0x8012E700u + (u32)(((s16)(pp_ld_s32(((0x8011650Cu + (u32)(i) * 64u) + 4 /*.handle*/))))) * 68u) + 60 /*.color*/), (_fp + 44), 4u);
                pp_copy(((0x8012E700u + (u32)(((s16)(pp_ld_s32(((0x8011650Cu + (u32)((i + 14)) * 64u) + 4 /*.handle*/))))) * 68u) + 60 /*.color*/), (_fp + 44), 4u);
                if ((pp_ld_s32((0x80116D14u + (u32)(i) * 4u)) == 0))
                    {
                        pp_call_v(0x8008AE8Cu, "iii", "model_data_load", 3, pp_ai((u32)(pp_ld_s32(((0x8011650Cu + (u32)(i) * 64u) + 4 /*.handle*/)))), pp_ai((u32)(0)), pp_ai((u32)(15)));
                        pp_call_v(0x8008AE8Cu, "iii", "model_data_load", 3, pp_ai((u32)(pp_ld_s32(((0x8011650Cu + (u32)((i + 14)) * 64u) + 4 /*.handle*/)))), pp_ai((u32)(0)), pp_ai((u32)(15)));
                        pp_st_u8(((0x8011650Cu + (u32)(i) * 64u) + 60 /*.alpha*/), ((u8)(0)));
                    }
                else
                    {
                        if ((((s32)(pp_ld_u8(((_fp + 44) + 3 /*.a*/)))) == 0))
                            {
                                pp_call_v(0x8008AE8Cu, "iii", "model_data_load", 3, pp_ai((u32)(pp_ld_s32(((0x8011650Cu + (u32)(i) * 64u) + 4 /*.handle*/)))), pp_ai((u32)(0)), pp_ai((u32)(15)));
                                pp_call_v(0x8008AE8Cu, "iii", "model_data_load", 3, pp_ai((u32)(pp_ld_s32(((0x8011650Cu + (u32)((i + 14)) * 64u) + 4 /*.handle*/)))), pp_ai((u32)(0)), pp_ai((u32)(15)));
                            }
                        else
                            {
                                pp_call_v(0x8008B0D8u, "iii", "model_transform_setup", 3, pp_ai((u32)(pp_ld_s32(((0x8011650Cu + (u32)(i) * 64u) + 4 /*.handle*/)))), pp_ai((u32)(0)), pp_ai((u32)(15)));
                                pp_call_v(0x8008B0D8u, "iii", "model_transform_setup", 3, pp_ai((u32)(pp_ld_s32(((0x8011650Cu + (u32)((i + 14)) * 64u) + 4 /*.handle*/)))), pp_ai((u32)(0)), pp_ai((u32)(15)));
                            }
                        (yi = (s32)((f32)yi - (f32)(0x1.4000000000000p+5f)));
                    }
            }
        if ((((s32)(flag)) == 1))
            pp_st_f32(0x80152740u, 0x0.0p+0f);
        pp_st_s32(0x80116D10u, 0);
    }
}

PPRet pp_thunk_func_800DA2C0(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800DA2C0();
    return r;
}
const PPPortInfo pp_info_func_800DA2C0 = { "func_800DA2C0", 0x800DA2C0u, "", 'v', 32, pp_thunk_func_800DA2C0, 'g' };

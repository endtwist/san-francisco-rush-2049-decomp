/* GENERATED FILE — build output of tools/port2/loop/gen.py. DO NOT EDIT.
 *   function : func_800D6914
 *   ROM addr : 0x800D6914   size: 1260 bytes   batch: wave2/loop
 *   source   : SFRush2049-decomp/cloud/work/frontier/w10e/func_800D6914/best.c:func_800D6914 (attempt candidate, NOT byte-matched; sliced)
 *   generator: port.py 1.1 (c17a3b7533) via tools/port2 pre-pass
 * Bar: behavioural identity with the ROM (gamecore/wave2/loop/test.sh oracle).
 * Hand fixes go in gamecore/wave2/loop/overrides/func_800D6914.c. */
#include "pp_rt.h"

void pp_func_800D6914(void);

/* func_800D6914 @ 0x800D6914: mechanically ported by port.py */
void pp_func_800D6914(void)
{
    PP_FRAME(_fp, 64);
    {
        s32 i;
        s32 name;
        f32 d;
        f32 sel_y;
        f32 k;
        f32 y;
        if ((pp_ld_s32(0x801105B4u) == 0))
            return;
        (y = (f32)(0x1.9000000000000p+6f));
        for ((i = (s32)(0)); (i < 4); (i++))
            {
                if ((i == pp_ld_s32(0x80110638u)))
                    {
                        (sel_y = (f32)(y));
                        if ((pp_ld_f32(((0x801102B4u + (u32)(i) * 64u) + 8 /*.ang*/)) < 0x1.921fb60000000p+1f))
                            ({ u32 _t1 = ((0x801102B4u + (u32)(i) * 64u) + 8 /*.ang*/); pp_st_f32(_t1, (f32)((f32)pp_ld_f32(_t1) + (f32)((0x1.921fb60000000p+3f * pp_ld_f32(0x8002EB94u))))); });
                        if (((0x1.921fb60000000p+1f < pp_ld_f32(((0x801102B4u + (u32)(i) * 64u) + 8 /*.ang*/))) || (pp_ld_s32(0x801105B8u) == 1)))
                            pp_st_f32(((0x801102B4u + (u32)(i) * 64u) + 8 /*.ang*/), 0x1.921fb60000000p+1f);
                    }
                else
                    {
                        if ((0x0.0p+0f < pp_ld_f32(((0x801102B4u + (u32)(i) * 64u) + 8 /*.ang*/))))
                            ({ u32 _t2 = ((0x801102B4u + (u32)(i) * 64u) + 8 /*.ang*/); pp_st_f32(_t2, (f32)((f32)pp_ld_f32(_t2) - (f32)((0x1.921fb60000000p+3f * pp_ld_f32(0x8002EB94u))))); });
                        if (((pp_ld_f32(((0x801102B4u + (u32)(i) * 64u) + 8 /*.ang*/)) < 0x0.0p+0f) || (pp_ld_s32(0x801105B8u) == 1)))
                            pp_st_f32(((0x801102B4u + (u32)(i) * 64u) + 8 /*.ang*/), 0x0.0p+0f);
                    }
                pp_call_i(0x80007C68u, "iii", "memcpy", 3, pp_ai((u32)(((u32)(((0x801102B4u + (u32)(i) * 64u) + 12 /*.mat*/))))), pp_ai((u32)(((u32)(0x8011418Cu)))), pp_ai((u32)(((u32)(36)))));
                pp_call_i(0x80007C68u, "iii", "memcpy", 3, pp_ai((u32)(((u32)((_fp + 48))))), pp_ai((u32)(((u32)(((0x801102B4u + (u32)(i) * 64u) + 48 /*.pos*/))))), pp_ai((u32)(((u32)(12)))));
                pp_st_f32((((0x801102B4u + (u32)(i) * 64u) + 48 /*.pos*/) + (u32)(0) * 4u), (-0x1.6800000000000p+6f));
                pp_st_f32((((0x801102B4u + (u32)(i) * 64u) + 48 /*.pos*/) + (u32)(1) * 4u), y);
                pp_st_f32((((0x801102B4u + (u32)(i) * 64u) + 48 /*.pos*/) + (u32)(2) * 4u), 0x1.2c00000000000p+8f);
                if ((pp_ld_s32(0x801105B8u) == 0))
                    {
                        if (((pp_ld_f32(((_fp + 48) + (u32)(1) * 4u)) + (0x1.6800000000000p+7f * pp_ld_f32(0x8002EB94u))) < pp_ld_f32((((0x801102B4u + (u32)(i) * 64u) + 48 /*.pos*/) + (u32)(1) * 4u))))
                            pp_st_f32((((0x801102B4u + (u32)(i) * 64u) + 48 /*.pos*/) + (u32)(1) * 4u), (pp_ld_f32(((_fp + 48) + (u32)(1) * 4u)) + (0x1.6800000000000p+7f * pp_ld_f32(0x8002EB94u))));
                        if ((pp_ld_f32((((0x801102B4u + (u32)(i) * 64u) + 48 /*.pos*/) + (u32)(1) * 4u)) < (pp_ld_f32(((_fp + 48) + (u32)(1) * 4u)) - (0x1.6800000000000p+7f * pp_ld_f32(0x8002EB94u)))))
                            pp_st_f32((((0x801102B4u + (u32)(i) * 64u) + 48 /*.pos*/) + (u32)(1) * 4u), (pp_ld_f32(((_fp + 48) + (u32)(1) * 4u)) - (0x1.6800000000000p+7f * pp_ld_f32(0x8002EB94u))));
                    }
                pp_st_f32(((0x801102B4u + (u32)((i + 4)) * 64u) + 8 /*.ang*/), pp_ld_f32(((0x801102B4u + (u32)(i) * 64u) + 8 /*.ang*/)));
                pp_st_f32((((0x801102B4u + (u32)((i + 4)) * 64u) + 48 /*.pos*/) + (u32)(0) * 4u), 0x1.2c00000000000p+7f);
                pp_st_f32((((0x801102B4u + (u32)((i + 4)) * 64u) + 48 /*.pos*/) + (u32)(1) * 4u), pp_ld_f32((((0x801102B4u + (u32)(i) * 64u) + 48 /*.pos*/) + (u32)(1) * 4u)));
                pp_st_f32((((0x801102B4u + (u32)((i + 4)) * 64u) + 48 /*.pos*/) + (u32)(2) * 4u), pp_ld_f32((((0x801102B4u + (u32)(i) * 64u) + 48 /*.pos*/) + (u32)(2) * 4u)));
                pp_call_v(0x800B5898u, "fi", "func_800B5898", 2, pp_af((pp_ld_f32(((0x801102B4u + (u32)(i) * 64u) + 8 /*.ang*/)) - 0x1.921fb60000000p+0f)), pp_ai((u32)(((0x801102B4u + (u32)(i) * 64u) + 12 /*.mat*/))));
                pp_call_i(0x80007C68u, "iii", "memcpy", 3, pp_ai((u32)(((u32)(((0x801102B4u + (u32)((i + 4)) * 64u) + 12 /*.mat*/))))), pp_ai((u32)(((u32)(((0x801102B4u + (u32)(i) * 64u) + 12 /*.mat*/))))), pp_ai((u32)(((u32)(36)))));
                if ((0x1.921fb60000000p+0f < pp_ld_f32(((0x801102B4u + (u32)(i) * 64u) + 8 /*.ang*/))))
                    (name = (s32)(((s32)pp_call_i(0x800B24ECu, "iiiii", "func_800B24EC", 5, pp_ai((u32)((((u32)(2148661004u))))), pp_ai((u32)((_fp + 60))), pp_ai((u32)(0)), pp_ai((u32)(((s32)(((s8)(((((s32)(pp_ld_u8(0x80140BDCu))) - 1)))))))), pp_ai((u32)(1))))));
                else
                    (name = (s32)(((s32)pp_call_i(0x800B24ECu, "iiiii", "func_800B24EC", 5, pp_ai((u32)((((u32)(2148661020u))))), pp_ai((u32)((_fp + 60))), pp_ai((u32)(0)), pp_ai((u32)(((s32)(((s8)(((((s32)(pp_ld_u8(0x80140BDCu))) - 1)))))))), pp_ai((u32)(1))))));
                pp_call_v(0x8008D870u, "iii", "func_8008D870", 3, pp_ai((u32)(((s16)(pp_ld_s32(((0x801102B4u + (u32)(i) * 64u) + 4 /*.handle*/)))))), pp_ai((u32)(name)), pp_ai((u32)((-1))));
                pp_call_v(0x8008D870u, "iii", "func_8008D870", 3, pp_ai((u32)(((s16)(pp_ld_s32(((0x801102B4u + (u32)((i + 4)) * 64u) + 4 /*.handle*/)))))), pp_ai((u32)(name)), pp_ai((u32)((-1))));
                pp_call_v(0x8008B0D8u, "iii", "model_transform_setup", 3, pp_ai((u32)(pp_ld_s32(((0x801102B4u + (u32)(i) * 64u) + 4 /*.handle*/)))), pp_ai((u32)(0)), pp_ai((u32)(15)));
                pp_call_v(0x8008B0D8u, "iii", "model_transform_setup", 3, pp_ai((u32)(pp_ld_s32(((0x801102B4u + (u32)((i + 4)) * 64u) + 4 /*.handle*/)))), pp_ai((u32)(0)), pp_ai((u32)(15)));
                (y = (f32)((f32)y - (f32)(0x1.4000000000000p+5f)));
            }
        pp_call_i(0x80007C68u, "iii", "memcpy", 3, pp_ai((u32)(((u32)((_fp + 48))))), pp_ai((u32)(((u32)(((0x801102B4u + (u32)(8) * 64u) + 48 /*.pos*/))))), pp_ai((u32)(((u32)(12)))));
        ({ u32 _t3 = ((0x801102B4u + (u32)(8) * 64u) + 8 /*.ang*/); pp_st_f32(_t3, (f32)((f32)pp_ld_f32(_t3) + (f32)((0x1.921fb60000000p+2f * pp_ld_f32(0x8002EB94u))))); });
        if ((0x1.921fb60000000p+2f < pp_ld_f32(((0x801102B4u + (u32)(8) * 64u) + 8 /*.ang*/))))
            ({ u32 _t4 = ((0x801102B4u + (u32)(8) * 64u) + 8 /*.ang*/); pp_st_f32(_t4, (f32)((f32)pp_ld_f32(_t4) - (f32)(0x1.921fb60000000p+2f))); });
        pp_call_i(0x80007C68u, "iii", "memcpy", 3, pp_ai((u32)(((u32)(((0x801102B4u + (u32)(8) * 64u) + 12 /*.mat*/))))), pp_ai((u32)(((u32)(0x8011418Cu)))), pp_ai((u32)(((u32)(36)))));
        pp_st_f32((((0x801102B4u + (u32)(8) * 64u) + 48 /*.pos*/) + (u32)(0) * 4u), (-0x1.4000000000000p+7f));
        pp_st_f32((((0x801102B4u + (u32)(8) * 64u) + 48 /*.pos*/) + (u32)(2) * 4u), 0x1.c200000000000p+7f);
        pp_st_f32((((0x801102B4u + (u32)(8) * 64u) + 48 /*.pos*/) + (u32)(1) * 4u), ((sel_y * 0x1.c200000000000p+7f) / 0x1.2c00000000000p+8f));
        if ((pp_ld_s32(0x801105B8u) == 0))
            {
                (y = (f32)(pp_ld_f32((((0x801102B4u + (u32)(8) * 64u) + 48 /*.pos*/) + (u32)(1) * 4u))));
                if ((pp_ld_f32(0x801543D0u) < ((fabsf((y - pp_ld_f32(((_fp + 48) + (u32)(1) * 4u)))) * 0x1.e000000000000p+5f) / 0x1.4000000000000p+3f)))
                    {
                        pp_st_f32(0x801543D0u, ((fabsf((y - pp_ld_f32(((_fp + 48) + (u32)(1) * 4u)))) * 0x1.e000000000000p+5f) / 0x1.4000000000000p+3f));
                        pp_st_f32(0x801543D0u, (((pp_ld_f32(0x801543D0u) < (0x1.0e00000000000p+9f * pp_ld_f32(0x801105BCu)))) ? pp_ld_f32(0x801543D0u) : (0x1.0e00000000000p+9f * pp_ld_f32(0x801105BCu))));
                        pp_st_f32(0x801543D0u, ((((0x1.6800000000000p+7f * pp_ld_f32(0x801105BCu)) < pp_ld_f32(0x801543D0u))) ? pp_ld_f32(0x801543D0u) : (0x1.6800000000000p+7f * pp_ld_f32(0x801105BCu))));
                    }
                if (((pp_ld_f32(((_fp + 48) + (u32)(1) * 4u)) + (pp_ld_f32(0x801543D0u) * pp_ld_f32(0x8002EB94u))) < y))
                    pp_st_f32((((0x801102B4u + (u32)(8) * 64u) + 48 /*.pos*/) + (u32)(1) * 4u), (pp_ld_f32(((_fp + 48) + (u32)(1) * 4u)) + (pp_ld_f32(0x801543D0u) * pp_ld_f32(0x8002EB94u))));
                else
                    if ((y < (pp_ld_f32(((_fp + 48) + (u32)(1) * 4u)) - (pp_ld_f32(0x801543D0u) * pp_ld_f32(0x8002EB94u)))))
                        pp_st_f32((((0x801102B4u + (u32)(8) * 64u) + 48 /*.pos*/) + (u32)(1) * 4u), (pp_ld_f32(((_fp + 48) + (u32)(1) * 4u)) - (pp_ld_f32(0x801543D0u) * pp_ld_f32(0x8002EB94u))));
                    else
                        pp_st_f32(0x801543D0u, (0x1.6800000000000p+7f * pp_ld_f32(0x801105BCu)));
            }
        pp_call_v(0x800B5940u, "fi", "func_800B5940", 2, pp_af(pp_ld_f32(((0x801102B4u + (u32)(8) * 64u) + 8 /*.ang*/))), pp_ai((u32)(((0x801102B4u + (u32)(8) * 64u) + 12 /*.mat*/))));
        pp_call_v(0x800B5898u, "fi", "func_800B5898", 2, pp_af(0x1.921fb60000000p+0f), pp_ai((u32)(((0x801102B4u + (u32)(8) * 64u) + 12 /*.mat*/))));
        pp_call_v(0x8008B32Cu, "iif", "func_8008B32C", 3, pp_ai((u32)(((0x801102B4u + (u32)(8) * 64u) + 12 /*.mat*/))), pp_ai((u32)(((0x801102B4u + (u32)(8) * 64u) + 12 /*.mat*/))), pp_af(0x1.99999a0000000p-2f));
        pp_st_s32(0x801105B8u, 0);
    }
}

PPRet pp_thunk_func_800D6914(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800D6914();
    return r;
}
const PPPortInfo pp_info_func_800D6914 = { "func_800D6914", 0x800D6914u, "", 'v', 32, pp_thunk_func_800D6914, 'g' };

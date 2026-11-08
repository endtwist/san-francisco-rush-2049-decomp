/* wave-2 ui (docs/040 A.2/B.4 behavioural identity; gamecore/wave2/ui/STATUS.md)
 *   function : attract_or_transition
 *   ROM addr : 0x800EDDC0   size: 2076 bytes   image: game
 *   source   : SFRush2049-decomp/cloud/work/near_miss_B136/attract_or_transition_O2.c : attract_or_transition (attempt, slice)
 *   oracle   : PASS 46/46 differentials on gamecore/wave2/ui/test/cases.txt
 * Written by tools/port2/ui/choose.py from a tools/port/port.py transform (or a
 * hand override in gamecore/wave2/ui/overrides/). Do not edit: fix the override. */
#include "pp_rt.h"

void pp_attract_or_transition(void);

/* attract_or_transition @ 0x800EDDC0: mechanically ported by port.py */
void pp_attract_or_transition(void)
{
    {
        u32 frame;
        u32 color;
        s32 layout;
        (frame = (u32)((0x80156BE0u + (u32)(pp_ld_s8(0x8015F72Du)) * 128u)));
        pp_st_u32(0x8015B250u, pp_ld_u32((frame + 88 /*Frame128.commands*/)));
        pp_st_u32(0x8015B260u, ((u32)(pp_ld_u32(0x8015B250u)) + (u32)(1728) * 1u));
        pp_st_u32(0x801497C8u, ((u32)((((u32)(pp_ld_u32(0x8015B250u)) + (u32)(40128) * 1u)))));
        do
            {
                u32 command = (u32)(({ u32 _t1 = 0x801497C8u; u32 _o = pp_ld_u32(_t1); u32 _n = (u32)(_o + 8); pp_st_u32(_t1, _n); _o; }));
                pp_st_u32((command + 0 /*Gfx.w0*/), (3674603520u));
                pp_st_u32((command + 4 /*Gfx.w1*/), ((u32)((0))));
            }
        while (0);
        do
            {
                u32 command = (u32)(({ u32 _t2 = 0x801497C8u; u32 _o = pp_ld_u32(_t2); u32 _n = (u32)(_o + 8); pp_st_u32(_t2, _n); _o; }));
                pp_st_u32((command + 0 /*Gfx.w0*/), (3724541952u));
                pp_st_u32((command + 4 /*Gfx.w1*/), (((u32)(0x8002E528u))));
            }
        while (0);
        do
            {
                u32 command = (u32)(({ u32 _t3 = 0x801497C8u; u32 _o = pp_ld_u32(_t3); u32 _n = (u32)(_o + 8); pp_st_u32(_t3, _n); _o; }));
                pp_st_u32((command + 0 /*Gfx.w0*/), (3724541952u));
                pp_st_u32((command + 4 /*Gfx.w1*/), (((u32)(0x8002E4A0u))));
            }
        while (0);
        do
            {
                u32 command = (u32)(({ u32 _t4 = 0x801497C8u; u32 _o = pp_ld_u32(_t4); u32 _n = (u32)(_o + 8); pp_st_u32(_t4, _n); _o; }));
                pp_st_u32((command + 0 /*Gfx.w0*/), (4261412864u));
                pp_st_u32((command + 4 /*Gfx.w1*/), pp_call_i(0x8000D5C0u, "i", "osVirtualToPhysical", 1, pp_ai((u32)(pp_ld_u32(0x8002EBB0u)))));
            }
        while (0);
        do
            {
                u32 command = (u32)(({ u32 _t5 = 0x801497C8u; u32 _o = pp_ld_u32(_t5); u32 _n = (u32)(_o + 8); pp_st_u32(_t5, _n); _o; }));
                pp_st_u32((command + 0 /*Gfx.w0*/), (3875536896u));
                pp_st_u32((command + 4 /*Gfx.w1*/), ((u32)((0))));
            }
        while (0);
        do
            {
                u32 command = (u32)(({ u32 _t6 = 0x801497C8u; u32 _o = pp_ld_u32(_t6); u32 _n = (u32)(_o + 8); pp_st_u32(_t6, _n); _o; }));
                pp_st_u32((command + 0 /*Gfx.w0*/), (3808430593u));
                pp_st_u32((command + 4 /*Gfx.w1*/), ((u32)((3145728))));
            }
        while (0);
        do
            {
                u32 command = (u32)(({ u32 _t7 = 0x801497C8u; u32 _o = pp_ld_u32(_t7); u32 _n = (u32)(_o + 8); pp_st_u32(_t7, _n); _o; }));
                pp_st_u32((command + 0 /*Gfx.w0*/), ((4279238656u | ((u32)(((((pp_ld_s32(0x8002AFC0u) - 1)) & 4095)))))));
                pp_st_u32((command + 4 /*Gfx.w1*/), pp_call_i(0x8000D5C0u, "i", "osVirtualToPhysical", 1, pp_ai((u32)(pp_ld_u32(0x8002EBB0u)))));
            }
        while (0);
        do
            {
                u32 command = (u32)(({ u32 _t8 = 0x801497C8u; u32 _o = pp_ld_u32(_t8); u32 _n = (u32)(_o + 8); pp_st_u32(_t8, _n); _o; }));
                pp_st_u32((command + 0 /*Gfx.w0*/), (4143972352u));
                pp_st_u32((command + 4 /*Gfx.w1*/), (4294770684u));
            }
        while (0);
        do
            {
                u32 command = (u32)(({ u32 _t9 = 0x801497C8u; u32 _o = pp_ld_u32(_t9); u32 _n = (u32)(_o + 8); pp_st_u32(_t9, _n); _o; }));
                pp_st_u32((command + 0 /*Gfx.w0*/), (((4127195136u | ((u32)(((((((pp_ld_s32(0x8002AFC0u) - 1)) & 1023)) << 14))))) | ((u32)(((((((pp_ld_s32(0x8002AFC4u) - 1)) & 1023)) << 2)))))));
                pp_st_u32((command + 4 /*Gfx.w1*/), ((u32)((((((((0) & 1023)) << 14)) | (((((0) & 1023)) << 2)))))));
            }
        while (0);
        do
            {
                u32 command = (u32)(({ u32 _t10 = 0x801497C8u; u32 _o = pp_ld_u32(_t10); u32 _n = (u32)(_o + 8); pp_st_u32(_t10, _n); _o; }));
                pp_st_u32((command + 0 /*Gfx.w0*/), (3657433087u));
                pp_st_u32((command + 4 /*Gfx.w1*/), ((u32)((1))));
            }
        while (0);
        (color = (u32)(pp_ld_u32(0x80124FC8u)));
        do
            {
                u32 command = (u32)(({ u32 _t11 = 0x801497C8u; u32 _o = pp_ld_u32(_t11); u32 _n = (u32)(_o + 8); pp_st_u32(_t11, _n); _o; }));
                pp_st_u32((command + 0 /*Gfx.w0*/), (3875536896u));
                pp_st_u32((command + 4 /*Gfx.w1*/), ((u32)((0))));
            }
        while (0);
        do
            {
                u32 command = (u32)(({ u32 _t12 = 0x801497C8u; u32 _o = pp_ld_u32(_t12); u32 _n = (u32)(_o + 8); pp_st_u32(_t12, _n); _o; }));
                pp_st_u32((command + 0 /*Gfx.w0*/), ((4279238656u | ((u32)(((((pp_ld_s32(0x8002AFC0u) - 1)) & 4095)))))));
                pp_st_u32((command + 4 /*Gfx.w1*/), pp_call_i(0x8000D5C0u, "i", "osVirtualToPhysical", 1, pp_ai((u32)(pp_ld_u32((frame + 124 /*Frame128.colorBuffer*/))))));
            }
        while (0);
        do
            {
                u32 command = (u32)(({ u32 _t13 = 0x801497C8u; u32 _o = pp_ld_u32(_t13); u32 _n = (u32)(_o + 8); pp_st_u32(_t13, _n); _o; }));
                pp_st_u32((command + 0 /*Gfx.w0*/), (4143972352u));
                pp_st_u32((command + 4 /*Gfx.w1*/), color);
            }
        while (0);
        do
            {
                u32 command = (u32)(({ u32 _t14 = 0x801497C8u; u32 _o = pp_ld_u32(_t14); u32 _n = (u32)(_o + 8); pp_st_u32(_t14, _n); _o; }));
                pp_st_u32((command + 0 /*Gfx.w0*/), (((4127195136u | ((u32)(((((((pp_ld_s32(0x8002AFC0u) - 1)) & 1023)) << 14))))) | ((u32)(((((((pp_ld_s32(0x8002AFC4u) - 1)) & 1023)) << 2)))))));
                pp_st_u32((command + 4 /*Gfx.w1*/), ((u32)((((((((0) & 1023)) << 14)) | (((((0) & 1023)) << 2)))))));
            }
        while (0);
        (layout = (s32)(((s32)pp_call_i(0x800A6BE4u, "i", "wheel_render_full", 1, pp_ai((u32)(0))))));
        if ((layout == 1))
            {
                do
                    {
                        u32 command = (u32)(({ u32 _t15 = 0x801497C8u; u32 _o = pp_ld_u32(_t15); u32 _n = (u32)(_o + 8); pp_st_u32(_t15, _n); _o; }));
                        pp_st_u32((command + 0 /*Gfx.w0*/), (3875536896u));
                        pp_st_u32((command + 4 /*Gfx.w1*/), ((u32)((0))));
                    }
                while (0);
                do
                    {
                        u32 command = (u32)(({ u32 _t16 = 0x801497C8u; u32 _o = pp_ld_u32(_t16); u32 _n = (u32)(_o + 8); pp_st_u32(_t16, _n); _o; }));
                        pp_st_u32((command + 0 /*Gfx.w0*/), (4143972352u));
                        pp_st_u32((command + 4 /*Gfx.w1*/), ((u32)((65537))));
                    }
                while (0);
                do
                    {
                        u32 command = (u32)(({ u32 _t17 = 0x801497C8u; u32 _o = pp_ld_u32(_t17); u32 _n = (u32)(_o + 8); pp_st_u32(_t17, _n); _o; }));
                        pp_st_u32((command + 0 /*Gfx.w0*/), (((4127195136u | ((u32)(((((((pp_ld_s32(0x8002AFC0u) - 1)) & 1023)) << 14))))) | ((u32)(((((((pp_ld_s32(0x8002AFC4u) - 1)) & 1023)) << 2)))))));
                        pp_st_u32((command + 4 /*Gfx.w1*/), ((u32)((((((((pp_div_s32(((pp_ld_s32(0x8002AFC0u) * 3)), 4)) & 1023)) << 14)) | (((((0) & 1023)) << 2)))))));
                    }
                while (0);
                do
                    {
                        u32 command = (u32)(({ u32 _t18 = 0x801497C8u; u32 _o = pp_ld_u32(_t18); u32 _n = (u32)(_o + 8); pp_st_u32(_t18, _n); _o; }));
                        pp_st_u32((command + 0 /*Gfx.w0*/), (3875536896u));
                        pp_st_u32((command + 4 /*Gfx.w1*/), ((u32)((0))));
                    }
                while (0);
                do
                    {
                        u32 command = (u32)(({ u32 _t19 = 0x801497C8u; u32 _o = pp_ld_u32(_t19); u32 _n = (u32)(_o + 8); pp_st_u32(_t19, _n); _o; }));
                        pp_st_u32((command + 0 /*Gfx.w0*/), (((4127195136u | ((u32)(((((((pp_ld_s32(0x8002AFC0u) - 1)) & 1023)) << 14))))) | ((u32)((((((pp_div_s32(pp_ld_s32(0x8002AFC4u), 2)) & 1023)) << 2)))))));
                        pp_st_u32((command + 4 /*Gfx.w1*/), ((u32)((((((((0) & 1023)) << 14)) | ((((((pp_div_s32(pp_ld_s32(0x8002AFC4u), 2) - 1)) & 1023)) << 2)))))));
                    }
                while (0);
                do
                    {
                        u32 command = (u32)(({ u32 _t20 = 0x801497C8u; u32 _o = pp_ld_u32(_t20); u32 _n = (u32)(_o + 8); pp_st_u32(_t20, _n); _o; }));
                        pp_st_u32((command + 0 /*Gfx.w0*/), (3875536896u));
                        pp_st_u32((command + 4 /*Gfx.w1*/), ((u32)((0))));
                    }
                while (0);
                do
                    {
                        u32 command = (u32)(({ u32 _t21 = 0x801497C8u; u32 _o = pp_ld_u32(_t21); u32 _n = (u32)(_o + 8); pp_st_u32(_t21, _n); _o; }));
                        pp_st_u32((command + 0 /*Gfx.w0*/), (((4127195136u | ((u32)((((((1) & 1023)) << 14))))) | ((u32)(((((((pp_ld_s32(0x8002AFC4u) - 1)) & 1023)) << 2)))))));
                        pp_st_u32((command + 4 /*Gfx.w1*/), ((u32)((((((((0) & 1023)) << 14)) | (((((0) & 1023)) << 2)))))));
                    }
                while (0);
            }
        else
            if ((layout == 2))
                {
                    if ((((s32)(pp_ld_s16(0x80151AD0u))) == 3))
                        {
                            do
                                {
                                    u32 command = (u32)(({ u32 _t22 = 0x801497C8u; u32 _o = pp_ld_u32(_t22); u32 _n = (u32)(_o + 8); pp_st_u32(_t22, _n); _o; }));
                                    pp_st_u32((command + 0 /*Gfx.w0*/), (3875536896u));
                                    pp_st_u32((command + 4 /*Gfx.w1*/), ((u32)((0))));
                                }
                            while (0);
                            do
                                {
                                    u32 command = (u32)(({ u32 _t23 = 0x801497C8u; u32 _o = pp_ld_u32(_t23); u32 _n = (u32)(_o + 8); pp_st_u32(_t23, _n); _o; }));
                                    pp_st_u32((command + 0 /*Gfx.w0*/), (4143972352u));
                                    pp_st_u32((command + 4 /*Gfx.w1*/), ((u32)((65537))));
                                }
                            while (0);
                            do
                                {
                                    u32 command = (u32)(({ u32 _t24 = 0x801497C8u; u32 _o = pp_ld_u32(_t24); u32 _n = (u32)(_o + 8); pp_st_u32(_t24, _n); _o; }));
                                    pp_st_u32((command + 0 /*Gfx.w0*/), (((4127195136u | ((u32)(((((((pp_ld_s32(0x8002AFC0u) - 1)) & 1023)) << 14))))) | ((u32)(((((((pp_ld_s32(0x8002AFC4u) - 1)) & 1023)) << 2)))))));
                                    pp_st_u32((command + 4 /*Gfx.w1*/), ((u32)((((((((pp_div_s32(pp_ld_s32(0x8002AFC0u), 2)) & 1023)) << 14)) | (((((pp_div_s32(pp_ld_s32(0x8002AFC4u), 2)) & 1023)) << 2)))))));
                                }
                            while (0);
                        }
                    do
                        {
                            u32 command = (u32)(({ u32 _t25 = 0x801497C8u; u32 _o = pp_ld_u32(_t25); u32 _n = (u32)(_o + 8); pp_st_u32(_t25, _n); _o; }));
                            pp_st_u32((command + 0 /*Gfx.w0*/), (3875536896u));
                            pp_st_u32((command + 4 /*Gfx.w1*/), ((u32)((0))));
                        }
                    while (0);
                    do
                        {
                            u32 command = (u32)(({ u32 _t26 = 0x801497C8u; u32 _o = pp_ld_u32(_t26); u32 _n = (u32)(_o + 8); pp_st_u32(_t26, _n); _o; }));
                            pp_st_u32((command + 0 /*Gfx.w0*/), (4143972352u));
                            pp_st_u32((command + 4 /*Gfx.w1*/), ((u32)((65537))));
                        }
                    while (0);
                    do
                        {
                            u32 command = (u32)(({ u32 _t27 = 0x801497C8u; u32 _o = pp_ld_u32(_t27); u32 _n = (u32)(_o + 8); pp_st_u32(_t27, _n); _o; }));
                            pp_st_u32((command + 0 /*Gfx.w0*/), (((4127195136u | ((u32)((((((pp_div_s32(pp_ld_s32(0x8002AFC0u), 2)) & 1023)) << 14))))) | ((u32)(((((((pp_ld_s32(0x8002AFC4u) - 1)) & 1023)) << 2)))))));
                            pp_st_u32((command + 4 /*Gfx.w1*/), ((u32)(((((((((pp_div_s32(pp_ld_s32(0x8002AFC0u), 2) - 1)) & 1023)) << 14)) | (((((0) & 1023)) << 2)))))));
                        }
                    while (0);
                    do
                        {
                            u32 command = (u32)(({ u32 _t28 = 0x801497C8u; u32 _o = pp_ld_u32(_t28); u32 _n = (u32)(_o + 8); pp_st_u32(_t28, _n); _o; }));
                            pp_st_u32((command + 0 /*Gfx.w0*/), (3875536896u));
                            pp_st_u32((command + 4 /*Gfx.w1*/), ((u32)((0))));
                        }
                    while (0);
                    do
                        {
                            u32 command = (u32)(({ u32 _t29 = 0x801497C8u; u32 _o = pp_ld_u32(_t29); u32 _n = (u32)(_o + 8); pp_st_u32(_t29, _n); _o; }));
                            pp_st_u32((command + 0 /*Gfx.w0*/), (((4127195136u | ((u32)(((((((pp_ld_s32(0x8002AFC0u) - 1)) & 1023)) << 14))))) | ((u32)((((((pp_div_s32(pp_ld_s32(0x8002AFC4u), 2)) & 1023)) << 2)))))));
                            pp_st_u32((command + 4 /*Gfx.w1*/), ((u32)((((((((0) & 1023)) << 14)) | ((((((pp_div_s32(pp_ld_s32(0x8002AFC4u), 2) - 1)) & 1023)) << 2)))))));
                        }
                    while (0);
                }
        do
            {
                u32 command = (u32)(({ u32 _t30 = 0x801497C8u; u32 _o = pp_ld_u32(_t30); u32 _n = (u32)(_o + 8); pp_st_u32(_t30, _n); _o; }));
                pp_st_u32((command + 0 /*Gfx.w0*/), (3875536896u));
                pp_st_u32((command + 4 /*Gfx.w1*/), ((u32)((0))));
            }
        while (0);
        switch (pp_ld_s32(0x8015F738u))
            {
                case 0:
                    do
                        {
                            u32 command = (u32)(({ u32 _t31 = 0x801497C8u; u32 _o = pp_ld_u32(_t31); u32 _n = (u32)(_o + 8); pp_st_u32(_t31, _n); _o; }));
                            pp_st_u32((command + 0 /*Gfx.w0*/), (3808432641u));
                            pp_st_u32((command + 4 /*Gfx.w1*/), ((u32)((8192))));
                        }
                    while (0);
                break;
                case 1:
                    do
                        {
                            u32 command = (u32)(({ u32 _t32 = 0x801497C8u; u32 _o = pp_ld_u32(_t32); u32 _n = (u32)(_o + 8); pp_st_u32(_t32, _n); _o; }));
                            pp_st_u32((command + 0 /*Gfx.w0*/), (3808432641u));
                            pp_st_u32((command + 4 /*Gfx.w1*/), ((u32)((12288))));
                        }
                    while (0);
                break;
                case 2:
                    do
                        {
                            u32 command = (u32)(({ u32 _t33 = 0x801497C8u; u32 _o = pp_ld_u32(_t33); u32 _n = (u32)(_o + 8); pp_st_u32(_t33, _n); _o; }));
                            pp_st_u32((command + 0 /*Gfx.w0*/), (3808432641u));
                            pp_st_u32((command + 4 /*Gfx.w1*/), ((u32)((0))));
                        }
                    while (0);
                break;
            }
        switch (pp_ld_s32(0x80161380u))
            {
                case 0:
                    do
                        {
                            u32 command = (u32)(({ u32 _t34 = 0x801497C8u; u32 _o = pp_ld_u32(_t34); u32 _n = (u32)(_o + 8); pp_st_u32(_t34, _n); _o; }));
                            pp_st_u32((command + 0 /*Gfx.w0*/), (3808434177u));
                            pp_st_u32((command + 4 /*Gfx.w1*/), ((u32)((192))));
                        }
                    while (0);
                break;
                case 1:
                    do
                        {
                            u32 command = (u32)(({ u32 _t35 = 0x801497C8u; u32 _o = pp_ld_u32(_t35); u32 _n = (u32)(_o + 8); pp_st_u32(_t35, _n); _o; }));
                            pp_st_u32((command + 0 /*Gfx.w0*/), (3808434177u));
                            pp_st_u32((command + 4 /*Gfx.w1*/), ((u32)((64))));
                        }
                    while (0);
                break;
                case 2:
                    do
                        {
                            u32 command = (u32)(({ u32 _t36 = 0x801497C8u; u32 _o = pp_ld_u32(_t36); u32 _n = (u32)(_o + 8); pp_st_u32(_t36, _n); _o; }));
                            pp_st_u32((command + 0 /*Gfx.w0*/), (3808434177u));
                            pp_st_u32((command + 4 /*Gfx.w1*/), ((u32)((0))));
                        }
                    while (0);
                break;
                case 3:
                    do
                        {
                            u32 command = (u32)(({ u32 _t37 = 0x801497C8u; u32 _o = pp_ld_u32(_t37); u32 _n = (u32)(_o + 8); pp_st_u32(_t37, _n); _o; }));
                            pp_st_u32((command + 0 /*Gfx.w0*/), (3808434177u));
                            pp_st_u32((command + 4 /*Gfx.w1*/), ((u32)((128))));
                        }
                    while (0);
                break;
            }
        switch (pp_ld_s32(0x80161398u))
            {
                case 0:
                    pp_call_v(0x80007D20u, "i", "osViSetSpecialFeatures", 1, pp_ai((u32)(((u32)(128)))));
                break;
                case 1:
                    pp_call_v(0x80007D20u, "i", "osViSetSpecialFeatures", 1, pp_ai((u32)(((u32)(64)))));
                break;
            }
        if (pp_ld_s32(0x801613A4u))
            pp_call_v(0x80007D20u, "i", "osViSetSpecialFeatures", 1, pp_ai((u32)(((u32)(16)))));
        else
            pp_call_v(0x80007D20u, "i", "osViSetSpecialFeatures", 1, pp_ai((u32)(((u32)(32)))));
        pp_call_v(0x800A4934u, "", "sound_init", 0);
        pp_call_v(0x800EDCE8u, "", "world_trigger_check", 0);
    }
}

PPRet pp_thunk_attract_or_transition(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_attract_or_transition();
    return r;
}
const PPPortInfo pp_info_attract_or_transition = { "attract_or_transition", 0x800EDDC0u, "", 'v', 32, pp_thunk_attract_or_transition, 'g' };

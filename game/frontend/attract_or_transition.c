/*
 * attract_or_transition — sets up the command buffers and the display list of a frame.
 *
 * Picks the frame record (0x80156BE0 + 128 * the index byte 0x8015F72D), points the command, matrix and 2D list areas (0x8015B250, 0x8015B260, 0x801497C8) into its buffer, and writes the opening RDP and RSP commands
 * (framebuffer, Z buffer and viewport setup with physical addresses from osVirtualToPhysical), clears the screen, then reads the video mode and sets the VI special features. It starts the 2D list with ui_dl_begin and renders
 * the wheels (wheel_render_full) and world triggers.
 *
 * ROM: 0x800EDDC0 (2076 bytes)
 */
#include "pp_rt.h"

void pp_attract_or_transition(void);

void pp_attract_or_transition(void)
{
    {
        u32 frame;
        u32 color;
        s32 layout;
        frame = 0x80156BE0u + (u32)pp_ld_s8(0x8015F72Du) * 128u;
        pp_st_u32(0x8015B250u, pp_ld_u32(frame + 88 /*Frame128.commands*/));
        pp_st_u32(0x8015B260u, pp_ld_u32(0x8015B250u) + 1728 * 1u);
        pp_st_u32(0x801497C8u, pp_ld_u32(0x8015B250u) + 40128 * 1u);
        do
            {
                u32 command = ({ u32 _t1 = 0x801497C8u; u32 _o = pp_ld_u32(_t1); u32 _n = _o + 8; pp_st_u32(_t1, _n); _o; });
                pp_st_u32(command + 0 /*Gfx.w0*/, 3674603520u);
                pp_st_u32(command + 4 /*Gfx.w1*/, 0);
            }
        while (0);
        do
            {
                u32 command = ({ u32 _t2 = 0x801497C8u; u32 _o = pp_ld_u32(_t2); u32 _n = _o + 8; pp_st_u32(_t2, _n); _o; });
                pp_st_u32(command + 0 /*Gfx.w0*/, 3724541952u);
                pp_st_u32(command + 4 /*Gfx.w1*/, 0x8002E528u);
            }
        while (0);
        do
            {
                u32 command = ({ u32 _t3 = 0x801497C8u; u32 _o = pp_ld_u32(_t3); u32 _n = _o + 8; pp_st_u32(_t3, _n); _o; });
                pp_st_u32(command + 0 /*Gfx.w0*/, 3724541952u);
                pp_st_u32(command + 4 /*Gfx.w1*/, 0x8002E4A0u);
            }
        while (0);
        do
            {
                u32 command = ({ u32 _t4 = 0x801497C8u; u32 _o = pp_ld_u32(_t4); u32 _n = _o + 8; pp_st_u32(_t4, _n); _o; });
                pp_st_u32(command + 0 /*Gfx.w0*/, 4261412864u);
                pp_st_u32(command + 4 /*Gfx.w1*/, pp_call_i(0x8000D5C0u, "i", "osVirtualToPhysical", 1, pp_ai(pp_ld_u32(0x8002EBB0u))));
            }
        while (0);
        do
            {
                u32 command = ({ u32 _t5 = 0x801497C8u; u32 _o = pp_ld_u32(_t5); u32 _n = _o + 8; pp_st_u32(_t5, _n); _o; });
                pp_st_u32(command + 0 /*Gfx.w0*/, 3875536896u);
                pp_st_u32(command + 4 /*Gfx.w1*/, 0);
            }
        while (0);
        do
            {
                u32 command = ({ u32 _t6 = 0x801497C8u; u32 _o = pp_ld_u32(_t6); u32 _n = _o + 8; pp_st_u32(_t6, _n); _o; });
                pp_st_u32(command + 0 /*Gfx.w0*/, 3808430593u);
                pp_st_u32(command + 4 /*Gfx.w1*/, 3145728);
            }
        while (0);
        do
            {
                u32 command = ({ u32 _t7 = 0x801497C8u; u32 _o = pp_ld_u32(_t7); u32 _n = _o + 8; pp_st_u32(_t7, _n); _o; });
                pp_st_u32(command + 0 /*Gfx.w0*/, 4279238656u | (u32)((pp_ld_s32(0x8002AFC0u) - 1) & 4095));
                pp_st_u32(command + 4 /*Gfx.w1*/, pp_call_i(0x8000D5C0u, "i", "osVirtualToPhysical", 1, pp_ai(pp_ld_u32(0x8002EBB0u))));
            }
        while (0);
        do
            {
                u32 command = ({ u32 _t8 = 0x801497C8u; u32 _o = pp_ld_u32(_t8); u32 _n = _o + 8; pp_st_u32(_t8, _n); _o; });
                pp_st_u32(command + 0 /*Gfx.w0*/, 4143972352u);
                pp_st_u32(command + 4 /*Gfx.w1*/, 4294770684u);
            }
        while (0);
        do
            {
                u32 command = ({ u32 _t9 = 0x801497C8u; u32 _o = pp_ld_u32(_t9); u32 _n = _o + 8; pp_st_u32(_t9, _n); _o; });
                pp_st_u32(command + 0 /*Gfx.w0*/, 4127195136u | (u32)(((pp_ld_s32(0x8002AFC0u) - 1) & 1023) << 14) | (u32)(((pp_ld_s32(0x8002AFC4u) - 1) & 1023) << 2));
                pp_st_u32(command + 4 /*Gfx.w1*/, ((0 & 1023) << 14) | ((0 & 1023) << 2));
            }
        while (0);
        do
            {
                u32 command = ({ u32 _t10 = 0x801497C8u; u32 _o = pp_ld_u32(_t10); u32 _n = _o + 8; pp_st_u32(_t10, _n); _o; });
                pp_st_u32(command + 0 /*Gfx.w0*/, 3657433087u);
                pp_st_u32(command + 4 /*Gfx.w1*/, 1);
            }
        while (0);
        color = pp_ld_u32(0x80124FC8u);
        do
            {
                u32 command = ({ u32 _t11 = 0x801497C8u; u32 _o = pp_ld_u32(_t11); u32 _n = _o + 8; pp_st_u32(_t11, _n); _o; });
                pp_st_u32(command + 0 /*Gfx.w0*/, 3875536896u);
                pp_st_u32(command + 4 /*Gfx.w1*/, 0);
            }
        while (0);
        do
            {
                u32 command = ({ u32 _t12 = 0x801497C8u; u32 _o = pp_ld_u32(_t12); u32 _n = _o + 8; pp_st_u32(_t12, _n); _o; });
                pp_st_u32(command + 0 /*Gfx.w0*/, 4279238656u | (u32)((pp_ld_s32(0x8002AFC0u) - 1) & 4095));
                pp_st_u32(command + 4 /*Gfx.w1*/, pp_call_i(0x8000D5C0u, "i", "osVirtualToPhysical", 1, pp_ai(pp_ld_u32(frame + 124 /*Frame128.colorBuffer*/))));
            }
        while (0);
        do
            {
                u32 command = ({ u32 _t13 = 0x801497C8u; u32 _o = pp_ld_u32(_t13); u32 _n = _o + 8; pp_st_u32(_t13, _n); _o; });
                pp_st_u32(command + 0 /*Gfx.w0*/, 4143972352u);
                pp_st_u32(command + 4 /*Gfx.w1*/, color);
            }
        while (0);
        do
            {
                u32 command = ({ u32 _t14 = 0x801497C8u; u32 _o = pp_ld_u32(_t14); u32 _n = _o + 8; pp_st_u32(_t14, _n); _o; });
                pp_st_u32(command + 0 /*Gfx.w0*/, 4127195136u | (u32)(((pp_ld_s32(0x8002AFC0u) - 1) & 1023) << 14) | (u32)(((pp_ld_s32(0x8002AFC4u) - 1) & 1023) << 2));
                pp_st_u32(command + 4 /*Gfx.w1*/, ((0 & 1023) << 14) | ((0 & 1023) << 2));
            }
        while (0);
        layout = (s32)pp_call_i(0x800A6BE4u, "i", "wheel_render_full", 1, pp_ai(0));
        if (layout == 1)
            {
                do
                    {
                        u32 command = ({ u32 _t15 = 0x801497C8u; u32 _o = pp_ld_u32(_t15); u32 _n = _o + 8; pp_st_u32(_t15, _n); _o; });
                        pp_st_u32(command + 0 /*Gfx.w0*/, 3875536896u);
                        pp_st_u32(command + 4 /*Gfx.w1*/, 0);
                    }
                while (0);
                do
                    {
                        u32 command = ({ u32 _t16 = 0x801497C8u; u32 _o = pp_ld_u32(_t16); u32 _n = _o + 8; pp_st_u32(_t16, _n); _o; });
                        pp_st_u32(command + 0 /*Gfx.w0*/, 4143972352u);
                        pp_st_u32(command + 4 /*Gfx.w1*/, 65537);
                    }
                while (0);
                do
                    {
                        u32 command = ({ u32 _t17 = 0x801497C8u; u32 _o = pp_ld_u32(_t17); u32 _n = _o + 8; pp_st_u32(_t17, _n); _o; });
                        pp_st_u32(command + 0 /*Gfx.w0*/, 4127195136u | (u32)(((pp_ld_s32(0x8002AFC0u) - 1) & 1023) << 14) | (u32)(((pp_ld_s32(0x8002AFC4u) - 1) & 1023) << 2));
                        pp_st_u32(command + 4 /*Gfx.w1*/, (u32)(((pp_div_s32(pp_ld_s32(0x8002AFC0u) * 3, 4) & 1023) << 14) | ((0 & 1023) << 2)));
                    }
                while (0);
                do
                    {
                        u32 command = ({ u32 _t18 = 0x801497C8u; u32 _o = pp_ld_u32(_t18); u32 _n = _o + 8; pp_st_u32(_t18, _n); _o; });
                        pp_st_u32(command + 0 /*Gfx.w0*/, 3875536896u);
                        pp_st_u32(command + 4 /*Gfx.w1*/, 0);
                    }
                while (0);
                do
                    {
                        u32 command = ({ u32 _t19 = 0x801497C8u; u32 _o = pp_ld_u32(_t19); u32 _n = _o + 8; pp_st_u32(_t19, _n); _o; });
                        pp_st_u32(command + 0 /*Gfx.w0*/, 4127195136u | (u32)(((pp_ld_s32(0x8002AFC0u) - 1) & 1023) << 14) | (u32)((pp_div_s32(pp_ld_s32(0x8002AFC4u), 2) & 1023) << 2));
                        pp_st_u32(command + 4 /*Gfx.w1*/, (u32)(((0 & 1023) << 14) | (((pp_div_s32(pp_ld_s32(0x8002AFC4u), 2) - 1) & 1023) << 2)));
                    }
                while (0);
                do
                    {
                        u32 command = ({ u32 _t20 = 0x801497C8u; u32 _o = pp_ld_u32(_t20); u32 _n = _o + 8; pp_st_u32(_t20, _n); _o; });
                        pp_st_u32(command + 0 /*Gfx.w0*/, 3875536896u);
                        pp_st_u32(command + 4 /*Gfx.w1*/, 0);
                    }
                while (0);
                do
                    {
                        u32 command = ({ u32 _t21 = 0x801497C8u; u32 _o = pp_ld_u32(_t21); u32 _n = _o + 8; pp_st_u32(_t21, _n); _o; });
                        pp_st_u32(command + 0 /*Gfx.w0*/, 4127195136u | ((1 & 1023) << 14) | (u32)(((pp_ld_s32(0x8002AFC4u) - 1) & 1023) << 2));
                        pp_st_u32(command + 4 /*Gfx.w1*/, ((0 & 1023) << 14) | ((0 & 1023) << 2));
                    }
                while (0);
            }
        else
            if (layout == 2)
                {
                    if (pp_ld_s16(0x80151AD0u) == 3)
                        {
                            do
                                {
                                    u32 command = ({ u32 _t22 = 0x801497C8u; u32 _o = pp_ld_u32(_t22); u32 _n = _o + 8; pp_st_u32(_t22, _n); _o; });
                                    pp_st_u32(command + 0 /*Gfx.w0*/, 3875536896u);
                                    pp_st_u32(command + 4 /*Gfx.w1*/, 0);
                                }
                            while (0);
                            do
                                {
                                    u32 command = ({ u32 _t23 = 0x801497C8u; u32 _o = pp_ld_u32(_t23); u32 _n = _o + 8; pp_st_u32(_t23, _n); _o; });
                                    pp_st_u32(command + 0 /*Gfx.w0*/, 4143972352u);
                                    pp_st_u32(command + 4 /*Gfx.w1*/, 65537);
                                }
                            while (0);
                            do
                                {
                                    u32 command = ({ u32 _t24 = 0x801497C8u; u32 _o = pp_ld_u32(_t24); u32 _n = _o + 8; pp_st_u32(_t24, _n); _o; });
                                    pp_st_u32(command + 0 /*Gfx.w0*/, 4127195136u | (u32)(((pp_ld_s32(0x8002AFC0u) - 1) & 1023) << 14) | (u32)(((pp_ld_s32(0x8002AFC4u) - 1) & 1023) << 2));
                                    pp_st_u32(command + 4 /*Gfx.w1*/, (u32)(((pp_div_s32(pp_ld_s32(0x8002AFC0u), 2) & 1023) << 14) | ((pp_div_s32(pp_ld_s32(0x8002AFC4u), 2) & 1023) << 2)));
                                }
                            while (0);
                        }
                    do
                        {
                            u32 command = ({ u32 _t25 = 0x801497C8u; u32 _o = pp_ld_u32(_t25); u32 _n = _o + 8; pp_st_u32(_t25, _n); _o; });
                            pp_st_u32(command + 0 /*Gfx.w0*/, 3875536896u);
                            pp_st_u32(command + 4 /*Gfx.w1*/, 0);
                        }
                    while (0);
                    do
                        {
                            u32 command = ({ u32 _t26 = 0x801497C8u; u32 _o = pp_ld_u32(_t26); u32 _n = _o + 8; pp_st_u32(_t26, _n); _o; });
                            pp_st_u32(command + 0 /*Gfx.w0*/, 4143972352u);
                            pp_st_u32(command + 4 /*Gfx.w1*/, 65537);
                        }
                    while (0);
                    do
                        {
                            u32 command = ({ u32 _t27 = 0x801497C8u; u32 _o = pp_ld_u32(_t27); u32 _n = _o + 8; pp_st_u32(_t27, _n); _o; });
                            pp_st_u32(command + 0 /*Gfx.w0*/, 4127195136u | (u32)((pp_div_s32(pp_ld_s32(0x8002AFC0u), 2) & 1023) << 14) | (u32)(((pp_ld_s32(0x8002AFC4u) - 1) & 1023) << 2));
                            pp_st_u32(command + 4 /*Gfx.w1*/, (u32)((((pp_div_s32(pp_ld_s32(0x8002AFC0u), 2) - 1) & 1023) << 14) | ((0 & 1023) << 2)));
                        }
                    while (0);
                    do
                        {
                            u32 command = ({ u32 _t28 = 0x801497C8u; u32 _o = pp_ld_u32(_t28); u32 _n = _o + 8; pp_st_u32(_t28, _n); _o; });
                            pp_st_u32(command + 0 /*Gfx.w0*/, 3875536896u);
                            pp_st_u32(command + 4 /*Gfx.w1*/, 0);
                        }
                    while (0);
                    do
                        {
                            u32 command = ({ u32 _t29 = 0x801497C8u; u32 _o = pp_ld_u32(_t29); u32 _n = _o + 8; pp_st_u32(_t29, _n); _o; });
                            pp_st_u32(command + 0 /*Gfx.w0*/, 4127195136u | (u32)(((pp_ld_s32(0x8002AFC0u) - 1) & 1023) << 14) | (u32)((pp_div_s32(pp_ld_s32(0x8002AFC4u), 2) & 1023) << 2));
                            pp_st_u32(command + 4 /*Gfx.w1*/, (u32)(((0 & 1023) << 14) | (((pp_div_s32(pp_ld_s32(0x8002AFC4u), 2) - 1) & 1023) << 2)));
                        }
                    while (0);
                }
        do
            {
                u32 command = ({ u32 _t30 = 0x801497C8u; u32 _o = pp_ld_u32(_t30); u32 _n = _o + 8; pp_st_u32(_t30, _n); _o; });
                pp_st_u32(command + 0 /*Gfx.w0*/, 3875536896u);
                pp_st_u32(command + 4 /*Gfx.w1*/, 0);
            }
        while (0);
        switch (pp_ld_s32(0x8015F738u))
            {
                case 0:
                    do
                        {
                            u32 command = ({ u32 _t31 = 0x801497C8u; u32 _o = pp_ld_u32(_t31); u32 _n = _o + 8; pp_st_u32(_t31, _n); _o; });
                            pp_st_u32(command + 0 /*Gfx.w0*/, 3808432641u);
                            pp_st_u32(command + 4 /*Gfx.w1*/, 8192);
                        }
                    while (0);
                break;
                case 1:
                    do
                        {
                            u32 command = ({ u32 _t32 = 0x801497C8u; u32 _o = pp_ld_u32(_t32); u32 _n = _o + 8; pp_st_u32(_t32, _n); _o; });
                            pp_st_u32(command + 0 /*Gfx.w0*/, 3808432641u);
                            pp_st_u32(command + 4 /*Gfx.w1*/, 12288);
                        }
                    while (0);
                break;
                case 2:
                    do
                        {
                            u32 command = ({ u32 _t33 = 0x801497C8u; u32 _o = pp_ld_u32(_t33); u32 _n = _o + 8; pp_st_u32(_t33, _n); _o; });
                            pp_st_u32(command + 0 /*Gfx.w0*/, 3808432641u);
                            pp_st_u32(command + 4 /*Gfx.w1*/, 0);
                        }
                    while (0);
                break;
            }
        switch (pp_ld_s32(0x80161380u))
            {
                case 0:
                    do
                        {
                            u32 command = ({ u32 _t34 = 0x801497C8u; u32 _o = pp_ld_u32(_t34); u32 _n = _o + 8; pp_st_u32(_t34, _n); _o; });
                            pp_st_u32(command + 0 /*Gfx.w0*/, 3808434177u);
                            pp_st_u32(command + 4 /*Gfx.w1*/, 192);
                        }
                    while (0);
                break;
                case 1:
                    do
                        {
                            u32 command = ({ u32 _t35 = 0x801497C8u; u32 _o = pp_ld_u32(_t35); u32 _n = _o + 8; pp_st_u32(_t35, _n); _o; });
                            pp_st_u32(command + 0 /*Gfx.w0*/, 3808434177u);
                            pp_st_u32(command + 4 /*Gfx.w1*/, 64);
                        }
                    while (0);
                break;
                case 2:
                    do
                        {
                            u32 command = ({ u32 _t36 = 0x801497C8u; u32 _o = pp_ld_u32(_t36); u32 _n = _o + 8; pp_st_u32(_t36, _n); _o; });
                            pp_st_u32(command + 0 /*Gfx.w0*/, 3808434177u);
                            pp_st_u32(command + 4 /*Gfx.w1*/, 0);
                        }
                    while (0);
                break;
                case 3:
                    do
                        {
                            u32 command = ({ u32 _t37 = 0x801497C8u; u32 _o = pp_ld_u32(_t37); u32 _n = _o + 8; pp_st_u32(_t37, _n); _o; });
                            pp_st_u32(command + 0 /*Gfx.w0*/, 3808434177u);
                            pp_st_u32(command + 4 /*Gfx.w1*/, 128);
                        }
                    while (0);
                break;
            }
        switch (pp_ld_s32(0x80161398u))
            {
                case 0:
                    pp_call_v(0x80007D20u, "i", "osViSetSpecialFeatures", 1, pp_ai(128));
                break;
                case 1:
                    pp_call_v(0x80007D20u, "i", "osViSetSpecialFeatures", 1, pp_ai(64));
                break;
            }
        if (pp_ld_s32(0x801613A4u))
            pp_call_v(0x80007D20u, "i", "osViSetSpecialFeatures", 1, pp_ai(16));
        else
            pp_call_v(0x80007D20u, "i", "osViSetSpecialFeatures", 1, pp_ai(32));
        pp_call_v(0x800A4934u, "", "ui_dl_begin", 0);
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

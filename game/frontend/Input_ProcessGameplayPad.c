/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : Input_ProcessGameplayPad
 *   ROM addr : 0x800A04C4   size: 2720 bytes   image: game (0x80086A50)
 *   subsystem: render
 *   source   : SFRush2049-decomp/src/blob/groups/frontier_particle_knot/group.c (byte-matched; lock src/blob/groups/frontier_particle_knot/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/frontend/Input_ProcessGameplayPad.c (see docs/058). */
#include "pp_rt.h"

void pp_Input_ProcessGameplayPad(s32 arg0);

/* Input_ProcessGameplayPad @ 0x800A04C4: mechanically ported by port.py */
void pp_Input_ProcessGameplayPad(s32 arg0)
{
    {
        s32 i;
        pp_st_s32(0x8017A4B0u, 0);
        pp_st_s32(0x8017A638u, -1);
        pp_st_u32(0x8017A508u, 0);
        {
            u32 _g = ({ u32 _t1 = 0x801497C8u; u32 _o = pp_ld_u32(_t1); u32 _n = _o + 8; pp_st_u32(_t1, _n); _o; });
            pp_st_u32(_g + 0 /*.words*/ + 0 /*.w0*/, ((217 & (u32)((1 << 8) - 1)) << 24) | ((~(u32)(131072 | 262144) & ((1 << 24) - 1)) << 0));
            pp_st_u32(_g + 0 /*.words*/ + 4 /*.w1*/, 0);
        }
        ;
        pp_st_s8(0x80124F84u, 0);
        if (pp_ld_s16(0x80140618u) >= 0)
            {
                switch ((s32)pp_ld_s16(0x80140618u))
                    {
                        case 0:
                            {
                                {
                                    u32 _g = ({ u32 _t2 = 0x801497C8u; u32 _o = pp_ld_u32(_t2); u32 _n = _o + 8; pp_st_u32(_t2, _n); _o; });
                                    pp_st_u32(_g + 0 /*.words*/ + 0 /*.w0*/, ((219 & (u32)((1 << 8) - 1)) << 24) | ((2 & (u32)((1 << 8) - 1)) << 16) | ((0 & (u32)((1 << 16) - 1)) << 0));
                                    pp_st_u32(_g + 0 /*.words*/ + 4 /*.w1*/, 1 * 24);
                                }
                                ;
                                {
                                    u32 _g = ({ u32 _t3 = 0x801497C8u; u32 _o = pp_ld_u32(_t3); u32 _n = _o + 8; pp_st_u32(_t3, _n); _o; });
                                    pp_st_u32(_g + 0 /*.words*/ + 0 /*.w0*/, ((220 & (u32)((1 << 8) - 1)) << 24) | ((pp_div_u32(16u - 1, 8) & ((1 << 5) - 1)) << 19) | (((u32)pp_div_s32(1 * 24 + 24, 8) & ((1 << 8) - 1)) << 8) | ((10 & (u32)((1 << 8) - 1)) << 0));
                                    pp_st_u32(_g + 0 /*.words*/ + 4 /*.w1*/, pp_ld_u32(0x801406B8u) + 8 /*.l*/ + 0 * 16u);
                                }
                                ;
                                {
                                    u32 _g = ({ u32 _t4 = 0x801497C8u; u32 _o = pp_ld_u32(_t4); u32 _n = _o + 8; pp_st_u32(_t4, _n); _o; });
                                    pp_st_u32(_g + 0 /*.words*/ + 0 /*.w0*/, ((220 & (u32)((1 << 8) - 1)) << 24) | ((pp_div_u32(16u - 1, 8) & ((1 << 5) - 1)) << 19) | (((u32)pp_div_s32(2 * 24 + 24, 8) & ((1 << 8) - 1)) << 8) | ((10 & (u32)((1 << 8) - 1)) << 0));
                                    pp_st_u32(_g + 0 /*.words*/ + 4 /*.w1*/, pp_ld_u32(0x801406B8u) + 0 /*.a*/);
                                }
                                ;
                            }
                        ;
                        break;
                        case 1:
                            {
                                {
                                    u32 _g = ({ u32 _t5 = 0x801497C8u; u32 _o = pp_ld_u32(_t5); u32 _n = _o + 8; pp_st_u32(_t5, _n); _o; });
                                    pp_st_u32(_g + 0 /*.words*/ + 0 /*.w0*/, ((219 & (u32)((1 << 8) - 1)) << 24) | ((2 & (u32)((1 << 8) - 1)) << 16) | ((0 & (u32)((1 << 16) - 1)) << 0));
                                    pp_st_u32(_g + 0 /*.words*/ + 4 /*.w1*/, 1 * 24);
                                }
                                ;
                                {
                                    u32 _g = ({ u32 _t6 = 0x801497C8u; u32 _o = pp_ld_u32(_t6); u32 _n = _o + 8; pp_st_u32(_t6, _n); _o; });
                                    pp_st_u32(_g + 0 /*.words*/ + 0 /*.w0*/, ((220 & (u32)((1 << 8) - 1)) << 24) | ((pp_div_u32(16u - 1, 8) & ((1 << 5) - 1)) << 19) | (((u32)pp_div_s32(1 * 24 + 24, 8) & ((1 << 8) - 1)) << 8) | ((10 & (u32)((1 << 8) - 1)) << 0));
                                    pp_st_u32(_g + 0 /*.words*/ + 4 /*.w1*/, pp_ld_u32(0x801406B8u) + 8 /*.l*/ + 0 * 16u);
                                }
                                ;
                                {
                                    u32 _g = ({ u32 _t7 = 0x801497C8u; u32 _o = pp_ld_u32(_t7); u32 _n = _o + 8; pp_st_u32(_t7, _n); _o; });
                                    pp_st_u32(_g + 0 /*.words*/ + 0 /*.w0*/, ((220 & (u32)((1 << 8) - 1)) << 24) | ((pp_div_u32(16u - 1, 8) & ((1 << 5) - 1)) << 19) | (((u32)pp_div_s32(2 * 24 + 24, 8) & ((1 << 8) - 1)) << 8) | ((10 & (u32)((1 << 8) - 1)) << 0));
                                    pp_st_u32(_g + 0 /*.words*/ + 4 /*.w1*/, pp_ld_u32(0x801406B8u) + 0 /*.a*/);
                                }
                                ;
                            }
                        ;
                        break;
                        case 2:
                            {
                                {
                                    u32 _g = ({ u32 _t8 = 0x801497C8u; u32 _o = pp_ld_u32(_t8); u32 _n = _o + 8; pp_st_u32(_t8, _n); _o; });
                                    pp_st_u32(_g + 0 /*.words*/ + 0 /*.w0*/, ((219 & (u32)((1 << 8) - 1)) << 24) | ((2 & (u32)((1 << 8) - 1)) << 16) | ((0 & (u32)((1 << 16) - 1)) << 0));
                                    pp_st_u32(_g + 0 /*.words*/ + 4 /*.w1*/, 2 * 24);
                                }
                                ;
                                {
                                    u32 _g = ({ u32 _t9 = 0x801497C8u; u32 _o = pp_ld_u32(_t9); u32 _n = _o + 8; pp_st_u32(_t9, _n); _o; });
                                    pp_st_u32(_g + 0 /*.words*/ + 0 /*.w0*/, ((220 & (u32)((1 << 8) - 1)) << 24) | ((pp_div_u32(16u - 1, 8) & ((1 << 5) - 1)) << 19) | (((u32)pp_div_s32(1 * 24 + 24, 8) & ((1 << 8) - 1)) << 8) | ((10 & (u32)((1 << 8) - 1)) << 0));
                                    pp_st_u32(_g + 0 /*.words*/ + 4 /*.w1*/, pp_ld_u32(0x801406B8u) + 8 /*.l*/ + 0 * 16u);
                                }
                                ;
                                {
                                    u32 _g = ({ u32 _t10 = 0x801497C8u; u32 _o = pp_ld_u32(_t10); u32 _n = _o + 8; pp_st_u32(_t10, _n); _o; });
                                    pp_st_u32(_g + 0 /*.words*/ + 0 /*.w0*/, ((220 & (u32)((1 << 8) - 1)) << 24) | ((pp_div_u32(16u - 1, 8) & ((1 << 5) - 1)) << 19) | (((u32)pp_div_s32(2 * 24 + 24, 8) & ((1 << 8) - 1)) << 8) | ((10 & (u32)((1 << 8) - 1)) << 0));
                                    pp_st_u32(_g + 0 /*.words*/ + 4 /*.w1*/, pp_ld_u32(0x801406B8u) + 8 /*.l*/ + 1 * 16u);
                                }
                                ;
                                {
                                    u32 _g = ({ u32 _t11 = 0x801497C8u; u32 _o = pp_ld_u32(_t11); u32 _n = _o + 8; pp_st_u32(_t11, _n); _o; });
                                    pp_st_u32(_g + 0 /*.words*/ + 0 /*.w0*/, ((220 & (u32)((1 << 8) - 1)) << 24) | ((pp_div_u32(16u - 1, 8) & ((1 << 5) - 1)) << 19) | (((u32)pp_div_s32(3 * 24 + 24, 8) & ((1 << 8) - 1)) << 8) | ((10 & (u32)((1 << 8) - 1)) << 0));
                                    pp_st_u32(_g + 0 /*.words*/ + 4 /*.w1*/, pp_ld_u32(0x801406B8u) + 0 /*.a*/);
                                }
                                ;
                            }
                        ;
                        break;
                    }
            }
        pp_st_u32(0x80161434u, 0x80161498u + (u32)pp_ld_s8(0x8015F72Du) * 51200u);
        for (i = 0; i < pp_ld_u8(0x80146204u); i++)
            {
                pp_call_v(0x8009F058u, "ii", "func_8009F058", 2, pp_ai((u32)i), pp_ai(0x80150B70u + (u32)i * 152u));
            }
        {
            u32 _g = ({ u32 _t12 = 0x801497C8u; u32 _o = pp_ld_u32(_t12); u32 _n = _o + 8; pp_st_u32(_t12, _n); _o; });
            pp_st_u32(_g + 0 /*.words*/ + 0 /*.w0*/, ((217 & (u32)((1 << 8) - 1)) << 24) | ((~(u32)65536 & ((1 << 24) - 1)) << 0));
            pp_st_u32(_g + 0 /*.words*/ + 4 /*.w1*/, 0);
        }
        ;
        {
            u32 _g = ({ u32 _t13 = 0x801497C8u; u32 _o = pp_ld_u32(_t13); u32 _n = _o + 8; pp_st_u32(_t13, _n); _o; });
            pp_st_u32(_g + 0 /*.words*/ + 0 /*.w0*/, (231 & (u32)((1 << 8) - 1)) << 24);
            pp_st_u32(_g + 0 /*.words*/ + 4 /*.w1*/, 0);
        }
        ;
        {
            u32 _g = ({ u32 _t14 = 0x801497C8u; u32 _o = pp_ld_u32(_t14); u32 _n = _o + 8; pp_st_u32(_t14, _n); _o; });
            pp_st_u32(_g + 0 /*.words*/ + 0 /*.w0*/, ((237 & (u32)((1 << 8) - 1)) << 24) | (((u32)pp_f2i_s32((f32)0 * 4.0f) & ((1 << 12) - 1)) << 12) | (((u32)pp_f2i_s32((f32)0 * 4.0f) & ((1 << 12) - 1)) << 0));
            pp_st_u32(_g + 0 /*.words*/ + 4 /*.w1*/, ((0 & (u32)((1 << 2) - 1)) << 24) | (((u32)pp_f2i_s32((f32)pp_ld_s32(0x8002AFC0u) * 4.0f) & ((1 << 12) - 1)) << 12) | (((u32)pp_f2i_s32((f32)pp_ld_s32(0x8002AFC4u) * 4.0f) & ((1 << 12) - 1)) << 0));
        }
        ;
        {
            u32 _g = ({ u32 _t15 = 0x801497C8u; u32 _o = pp_ld_u32(_t15); u32 _n = _o + 8; pp_st_u32(_t15, _n); _o; });
            pp_st_u32(_g + 0 /*.words*/ + 0 /*.w0*/, ((226 & (u32)((1 << 8) - 1)) << 24) | (((32 - 2 - 1) & (u32)((1 << 8) - 1)) << 8) | (((1 - 1) & (u32)((1 << 8) - 1)) << 0));
            pp_st_u32(_g + 0 /*.words*/ + 4 /*.w1*/, 0 << 2);
        }
        ;
        {
            u32 _g = ({ u32 _t16 = 0x801497C8u; u32 _o = pp_ld_u32(_t16); u32 _n = _o + 8; pp_st_u32(_t16, _n); _o; });
            pp_st_u32(_g + 0 /*.words*/ + 0 /*.w0*/, ((227 & (u32)((1 << 8) - 1)) << 24) | (((32 - 20 - 2) & (u32)((1 << 8) - 1)) << 8) | (((2 - 1) & (u32)((1 << 8) - 1)) << 0));
            pp_st_u32(_g + 0 /*.words*/ + 4 /*.w1*/, 0 << 20);
        }
        ;
        {
            u32 _g = ({ u32 _t17 = 0x801497C8u; u32 _o = pp_ld_u32(_t17); u32 _n = _o + 8; pp_st_u32(_t17, _n); _o; });
            pp_st_u32(_g + 0 /*.words*/ + 0 /*.w0*/, ((227 & (u32)((1 << 8) - 1)) << 24) | (((32 - 12 - 2) & (u32)((1 << 8) - 1)) << 8) | (((2 - 1) & (u32)((1 << 8) - 1)) << 0));
            pp_st_u32(_g + 0 /*.words*/ + 4 /*.w1*/, 0 << 12);
        }
        ;
        if (arg0 != 0)
            {
                return;
            }
        if (pp_ld_s32(0x8002AFC4u) > 240)
            {
                pp_call_v(0x800878E0u, "i", "func_800878E0", 1, pp_ai(32768));
            }
        for (i = 0; i < pp_ld_s32(0x801613ACu); i++)
            {
                u32 e;
                u32 tex;
                u32 pal;
                s32 h;
                s32 sw;
                s32 th;
                s32 lines;
                s32 x;
                s32 y;
                s32 tile;
                s32 t;
                s32 next;
                s32 flip;
                s32 x1;
                e = 0x80140BF0u + (u32)i * 32u;
                tile = 0;
                tex = pp_ld_u32(e + 4 /*.tex*/);
                if (pp_ld_s8(e + 22 /*.hidden*/))
                    {
                        continue;
                    }
                if (pp_ld_u8(e + 21 /*.flags*/) & 128)
                    {
                        if (pp_ld_u32(e + 4 /*.tex*/) != 0)
                            {
                                pp_call_v(pp_ld_u32(e + 4 /*.tex*/), "i", "indirect", 1, pp_ai(pp_ld_u32(e + 0 /*.pal*/)));
                            }
                        continue;
                    }
                if (pp_ld_u16(e + 14 /*.mode*/) != 0)
                    {
                        pp_call_v(0x8008A644u, "i", "func_8008A644", 1, pp_ai(pp_ld_u16(e + 14 /*.mode*/)));
                    }
                else
                    {
                        pp_call_v(0x8008705Cu, "i", "func_8008705C", 1, pp_ai(16));
                    }
                if (pp_ld_u8(e + 21 /*.flags*/) & 4)
                    {
                        pp_call_v(0x800878E0u, "i", "func_800878E0", 1, pp_ai(4));
                    }
                else
                    {
                        pp_call_v(0x8008705Cu, "i", "func_8008705C", 1, pp_ai(4));
                    }
                if (pp_ld_s16(e + 16 /*.w*/) == 0 || pp_ld_s16(e + 18 /*.h*/) == 0)
                    {
                        continue;
                    }
                if (tex == 0)
                    {
                        if (pp_ld_u8(e + 20 /*.color*/) == 255)
                            {
                                pp_call_v(0x8008705Cu, "i", "func_8008705C", 1, pp_ai(32));
                            }
                        else
                            {
                                pp_call_v(0x8008A38Cu, "i", "func_8008A38C", 1, pp_ai(pp_ld_u8(e + 20 /*.color*/)));
                            }
                        x = pp_ld_s16(e + 10 /*.x*/);
                        y = pp_ld_s16(e + 12 /*.y*/);
                        flip = pp_ld_s16(e + 10 /*.x*/) + pp_ld_s16(e + 16 /*.w*/);
                        lines = pp_ld_s16(e + 12 /*.y*/) + pp_ld_s16(e + 18 /*.h*/);
                        pp_call_v(0x8008A3E4u, "iiii", "func_8008A3E4", 4, pp_ai((u32)x), pp_ai((u32)y), pp_ai((u32)(flip - 1)), pp_ai((u32)(lines - 1)));
                        pp_call_v(0x8008A46Cu, "iiiii", "func_8008A46C", 5, pp_ai((u32)x), pp_ai((u32)y), pp_ai((u32)flip), pp_ai((u32)lines), pp_ai(pp_ld_u32(e + 0 /*.pal*/)));
                        continue;
                    }
                x = pp_ld_s16(e + 10 /*.x*/);
                y = pp_ld_s16(e + 12 /*.y*/);
                lines = pp_ld_s16(e + 18 /*.h*/);
                if (pp_ld_s32(0x8002AFC4u) > 240)
                    {
                        lines = lines + lines;
                    }
                pp_call_v(0x8008A3E4u, "iiii", "func_8008A3E4", 4, pp_ai((u32)x), pp_ai((u32)y), pp_ai((u32)(x + pp_ld_s16(e + 16 /*.w*/) - 1)), pp_ai((u32)(y + lines - 1)));
                sw = pp_ld_s16(e + 30 /*.s1*/) - pp_ld_s16(e + 26 /*.s0*/) + 1;
                th = pp_ld_s16(e + 28 /*.t1*/) - pp_ld_s16(e + 24 /*.t0*/) + 1;
                flip = pp_ld_u16(tex + 16 /*.width*/);
                lines = pp_ld_u16(0x8011ED0Cu + (u32)(flip >> ((4 - pp_ld_u8(tex + 20 /*.siz*/)) & 31)) * 2u);
                if (pp_ld_u8(tex + 21 /*.fmt*/) == 2 || pp_ld_u8(tex + 21 /*.fmt*/) == 5)
                    {
                        lines = lines >> 1;
                    }
                if (lines < 2 || ((15 >> (pp_ld_u8(tex + 20 /*.siz*/) & 31)) & flip))
                    {
                        tile = 1;
                        if (pp_ld_u8(tex + 20 /*.siz*/) == 0)
                            {
                                lines = pp_div_s32(4096, pp_ld_u16(tex + 16 /*.width*/));
                            }
                        else
                            if (pp_ld_u8(tex + 20 /*.siz*/) == 1 || pp_ld_u8(tex + 20 /*.siz*/) == 2)
                                {
                                    lines = pp_div_s32(2048, pp_ld_u16(tex + 16 /*.width*/));
                                }
                            else
                                {
                                    lines = pp_div_s32(1024, pp_ld_u16(tex + 16 /*.width*/));
                                }
                    }
                flip = 0;
                if (pp_ld_u8(e + 21 /*.flags*/) & 8)
                    {
                        pp_call_v(0x8008705Cu, "i", "func_8008705C", 1, pp_ai(8));
                    }
                else
                    {
                        flip = 1;
                        pp_call_v(0x800878E0u, "i", "func_800878E0", 1, pp_ai(8));
                    }
                if (pp_ld_u8(e + 21 /*.flags*/) & 1)
                    {
                        pp_call_v(0x800878E0u, "i", "func_800878E0", 1, pp_ai(1));
                    }
                if (pp_ld_u8(e + 20 /*.color*/) == 255)
                    {
                        pp_call_v(0x8008705Cu, "i", "func_8008705C", 1, pp_ai(32));
                    }
                else
                    {
                        pp_call_v(0x8008A38Cu, "i", "func_8008A38C", 1, pp_ai(pp_ld_u8(e + 20 /*.color*/)));
                    }
                if (pp_ld_u32(e + 0 /*.pal*/) != 0)
                    {
                        pal = pp_ld_u32(e + 0 /*.pal*/);
                        pp_call_v(0x8008A148u, "iiii", "func_8008A148", 4, pp_ai((u32)pp_ld_s32(pal + 20 /*.table*/)), pp_ai((u32)(s32)pp_ld_u8(tex + 21 /*.fmt*/)), pp_ai((u32)(s32)pp_ld_u8(tex + 20 /*.siz*/)), pp_ai(0));
                    }
                else
                    if (pp_ld_s16(tex + 22 /*.palette*/) >= 0)
                        {
                            pal = pp_ld_u32(0x80138670u + (u32)(pp_ld_u16(e + 8 /*.model*/) >> 10) * 8u + 0 /*.pal*/) + (u32)pp_ld_s16(tex + 22 /*.palette*/) * 24u;
                            pp_call_v(0x8008A148u, "iiii", "func_8008A148", 4, pp_ai((u32)pp_ld_s32(pal + 20 /*.table*/)), pp_ai((u32)(s32)pp_ld_u8(tex + 21 /*.fmt*/)), pp_ai((u32)(s32)pp_ld_u8(tex + 20 /*.siz*/)), pp_ai(0));
                        }
                    else
                        if (pp_ld_u8(tex + 21 /*.fmt*/) == 3)
                            {
                                pp_st_u8(0x8011ED08u + 3 * 1u, pp_ld_u8(e + 20 /*.color*/));
                                pp_call_v(0x8008A148u, "iiii", "func_8008A148", 4, pp_ai(0x8011ED08u), pp_ai((u32)(s32)pp_ld_u8(tex + 21 /*.fmt*/)), pp_ai((u32)(s32)pp_ld_u8(tex + 20 /*.siz*/)), pp_ai(0));
                            }
                        else
                            if (pp_ld_u8(tex + 21 /*.fmt*/) != 0)
                                {
                                    if (pp_ld_s32(0x80138670u + (u32)(pp_ld_u16(e + 8 /*.model*/) >> 10) * 8u + 4 /*.count*/) != 0)
                                        {
                                            pal = pp_ld_u32(0x80138670u + (u32)(pp_ld_u16(e + 8 /*.model*/) >> 10) * 8u + 0 /*.pal*/);
                                            pp_call_v(0x8008A148u, "iiii", "func_8008A148", 4, pp_ai((u32)pp_ld_s32(pal + 20 /*.table*/)), pp_ai((u32)(s32)pp_ld_u8(tex + 21 /*.fmt*/)), pp_ai((u32)(s32)pp_ld_u8(tex + 20 /*.siz*/)), pp_ai(0));
                                        }
                                }
                if (pp_ld_s16(e + 28 /*.t1*/) >= pp_ld_u16(tex + 18 /*.height*/))
                    {
                        pp_st_s16(e + 28 /*.t1*/, (s16)(pp_ld_u16(tex + 18 /*.height*/) - 1));
                    }
                if (pp_ld_s16(e + 24 /*.t0*/) < 0)
                    {
                        t = 0;
                    }
                else
                    {
                        t = pp_ld_s16(e + 24 /*.t0*/);
                    }
                if (th < lines)
                    {
                        lines = th;
                    }
                if (flip)
                    {
                        while (t < pp_ld_s16(e + 28 /*.t1*/))
                            {
                                if (pp_ld_s16(e + 28 /*.t1*/) < t + lines)
                                    {
                                        lines = pp_ld_s16(e + 28 /*.t1*/) - t + 1;
                                    }
                                pp_call_v(0x80087A08u, "iiiiiiiiiii", "object_render", 11, pp_ai(pp_ld_u32(tex + 24 /*.image*/)), pp_ai(pp_ld_u8(tex + 21 /*.fmt*/)), pp_ai(pp_ld_u8(tex + 20 /*.siz*/)), pp_ai(pp_ld_u16(tex + 16 /*.width*/)), pp_ai(pp_ld_u16(tex + 18 /*.height*/)), pp_ai(0), pp_ai((u16)(pp_ld_u16(tex + 18 /*.height*/) - (t + lines))), pp_ai((u16)(sw - 1)), pp_ai((u16)(pp_ld_u16(tex + 18 /*.height*/) - t - 1)), pp_ai(0), pp_ai((u32)tile));
                                pp_call_v(0x80087110u, "iiiiii", "func_80087110", 6, pp_ai((u32)x), pp_ai((u32)y), pp_ai((u32)(x + sw - 1)), pp_ai((u32)(y + lines - 1)), pp_ai((u32)(s32)pp_ld_s16(e + 26 /*.s0*/)), pp_ai((u32)(pp_ld_u16(tex + 18 /*.height*/) - t - lines)));
                                if (pp_ld_s32(0x8002AFC4u) > 240)
                                    {
                                        y = y + lines;
                                    }
                                t = t + lines;
                                y = y + lines;
                            }
                    }
                else
                    {
                        while (t < pp_ld_s16(e + 28 /*.t1*/))
                            {
                                if (pp_ld_s16(e + 28 /*.t1*/) < t + lines)
                                    {
                                        lines = pp_ld_s16(e + 28 /*.t1*/) - t + 1;
                                    }
                                pp_call_v(0x80087A08u, "iiiiiiiiiii", "object_render", 11, pp_ai(pp_ld_u32(tex + 24 /*.image*/)), pp_ai(pp_ld_u8(tex + 21 /*.fmt*/)), pp_ai(pp_ld_u8(tex + 20 /*.siz*/)), pp_ai(pp_ld_u16(tex + 16 /*.width*/)), pp_ai(pp_ld_u16(tex + 18 /*.height*/)), pp_ai(0), pp_ai((u16)t), pp_ai((u16)(sw - 1)), pp_ai((u16)(t + lines - 1)), pp_ai(0), pp_ai((u32)tile));
                                pp_call_v(0x80087110u, "iiiiii", "func_80087110", 6, pp_ai((u32)x), pp_ai((u32)y), pp_ai((u32)(x + sw - 1)), pp_ai((u32)(y + lines - 1)), pp_ai((u32)(s32)pp_ld_s16(e + 26 /*.s0*/)), pp_ai((u32)t));
                                if (pp_ld_s32(0x8002AFC4u) > 240)
                                    {
                                        y = y + lines;
                                    }
                                t = t + lines;
                                y = y + lines;
                            }
                    }
                if (pp_ld_u8(e + 21 /*.flags*/) & 1)
                    {
                        pp_call_v(0x8008705Cu, "i", "func_8008705C", 1, pp_ai(1));
                    }
            }
    }
}

PPRet pp_thunk_Input_ProcessGameplayPad(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_Input_ProcessGameplayPad((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_Input_ProcessGameplayPad = { "Input_ProcessGameplayPad", 0x800A04C4u, "i", 'v', 32, pp_thunk_Input_ProcessGameplayPad, 'g' };

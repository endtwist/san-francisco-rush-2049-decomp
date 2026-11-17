/*
 * draw_tex_rect — draws a clipped textured screen rectangle.
 *
 * Clips (x, y, right, bottom) against the screen clip box (left 0x8012E60C,
 * top 0x8012E668, right 0x8012E610, bottom 0x8012E674), shifting the texture
 * coordinates s, t to follow, and returns when nothing is left. Then appends a
 * texture-rectangle command (0xE4), its two follow-up words (0xE1 with s, t in
 * 5-bit fractions; 0xF1 with the s and t steps) to the display list at
 * 0x80149438. Flag word 0x8012E608 selects the mirrored variants: bit 4 flips
 * horizontally, bit 8 vertically, bit 0x8000 doubles the height and halves
 * the vertical step. When 0x8014A248 is nonzero the rectangle is drawn one pixel
 * larger on the right and bottom with the step in 1024ths or 512ths (copy mode).
 * Used for HUD, menu and font rectangles.
 *
 * ROM: 0x80087110 (1780 bytes)
 */
#include "pp_rt.h"

void pp_draw_tex_rect(s32 x, s32 y, s32 right, s32 bottom, s32 s, s32 t);

void pp_draw_tex_rect(s32 x, s32 y, s32 right, s32 bottom, s32 s, s32 t)
{
    {
        s32 height;
        s32 step;
        s32 offset;
        s32 texture_edge;
        if (x < pp_ld_s32(0x8012E60Cu))
            {
                if (!(pp_ld_s32(0x8012E608u) & 4))
                    s = s + (pp_ld_s32(0x8012E60Cu) - x);
                x = pp_ld_s32(0x8012E60Cu);
            }
        if (y < pp_ld_s32(0x8012E668u))
            {
                if (!(pp_ld_s32(0x8012E608u) & 8))
                    t = t + (pp_ld_s32(0x8012E668u) - y);
                y = pp_ld_s32(0x8012E668u);
            }
        if (right > pp_ld_s32(0x8012E610u))
            {
                if (pp_ld_s32(0x8012E608u) & 4)
                    s = s - pp_ld_s32(0x8012E610u) + right;
                right = pp_ld_s32(0x8012E610u);
            }
        if (bottom > pp_ld_s32(0x8012E674u))
            {
                if (pp_ld_s32(0x8012E608u) & 8)
                    t = t - pp_ld_s32(0x8012E674u) + bottom;
                bottom = pp_ld_s32(0x8012E674u);
            }
        if (right < x || bottom < y)
            return;
        if (!pp_ld_s32(0x8014A248u))
            {
                if ((pp_ld_s32(0x8012E608u) & 4) && (pp_ld_s32(0x8012E608u) & 8))
                    {
                        texture_edge = s + right;
                        s = texture_edge - x;
                        t = t + (bottom - y);
                        {
                            u32 _g = ({ u32 _t1 = 0x80149438u; u32 _o = pp_ld_u32(_t1); u32 _n = _o + 8; pp_st_u32(_t1, _n); _o; });
                            pp_st_u32(_g + 0 /*Gfx.words*/ + 0 /*.w0*/, ((228 & ((1u << 8) - 1)) << 24) | (((u32)(right << 2) & ((1u << 12) - 1)) << 12) | (((u32)(bottom << 2) & ((1u << 12) - 1)) << 0));
                            pp_st_u32(_g + 0 /*Gfx.words*/ + 4 /*.w1*/, ((0 & ((1u << 3) - 1)) << 24) | (((u32)(x << 2) & ((1u << 12) - 1)) << 12) | (((u32)(y << 2) & ((1u << 12) - 1)) << 0));
                            {
                                u32 _g = ({ u32 _t2 = 0x80149438u; u32 _o = pp_ld_u32(_t2); u32 _n = _o + 8; pp_st_u32(_t2, _n); _o; });
                                pp_st_u32(_g + 0 /*Gfx.words*/ + 0 /*.w0*/, (225 & ((1u << 8) - 1)) << 24);
                                pp_st_u32(_g + 0 /*Gfx.words*/ + 4 /*.w1*/, (((u32)(s << 5) & ((1u << 16) - 1)) << 16) | (((u32)(t << 5) & ((1u << 16) - 1)) << 0));
                            }
                            ;
                            {
                                u32 _g = ({ u32 _t3 = 0x80149438u; u32 _o = pp_ld_u32(_t3); u32 _n = _o + 8; pp_st_u32(_t3, _n); _o; });
                                pp_st_u32(_g + 0 /*Gfx.words*/ + 0 /*.w0*/, (241 & ((1u << 8) - 1)) << 24);
                                pp_st_u32(_g + 0 /*Gfx.words*/ + 4 /*.w1*/, (((u32)-4096 & ((1u << 16) - 1)) << 16) | (((u32)-1024 & ((1u << 16) - 1)) << 0));
                            }
                            ;
                        }
                        ;
                    }
                else
                    if (pp_ld_s32(0x8012E608u) & 4)
                        {
                            texture_edge = s + right;
                            s = texture_edge - x;
                            {
                                u32 _g = ({ u32 _t4 = 0x80149438u; u32 _o = pp_ld_u32(_t4); u32 _n = _o + 8; pp_st_u32(_t4, _n); _o; });
                                pp_st_u32(_g + 0 /*Gfx.words*/ + 0 /*.w0*/, ((228 & ((1u << 8) - 1)) << 24) | (((u32)(right << 2) & ((1u << 12) - 1)) << 12) | (((u32)(bottom << 2) & ((1u << 12) - 1)) << 0));
                                pp_st_u32(_g + 0 /*Gfx.words*/ + 4 /*.w1*/, ((0 & ((1u << 3) - 1)) << 24) | (((u32)(x << 2) & ((1u << 12) - 1)) << 12) | (((u32)(y << 2) & ((1u << 12) - 1)) << 0));
                                {
                                    u32 _g = ({ u32 _t5 = 0x80149438u; u32 _o = pp_ld_u32(_t5); u32 _n = _o + 8; pp_st_u32(_t5, _n); _o; });
                                    pp_st_u32(_g + 0 /*Gfx.words*/ + 0 /*.w0*/, (225 & ((1u << 8) - 1)) << 24);
                                    pp_st_u32(_g + 0 /*Gfx.words*/ + 4 /*.w1*/, (((u32)(s << 5) & ((1u << 16) - 1)) << 16) | (((u32)(t << 5) & ((1u << 16) - 1)) << 0));
                                }
                                ;
                                {
                                    u32 _g = ({ u32 _t6 = 0x80149438u; u32 _o = pp_ld_u32(_t6); u32 _n = _o + 8; pp_st_u32(_t6, _n); _o; });
                                    pp_st_u32(_g + 0 /*Gfx.words*/ + 0 /*.w0*/, (241 & ((1u << 8) - 1)) << 24);
                                    pp_st_u32(_g + 0 /*Gfx.words*/ + 4 /*.w1*/, (((u32)-4096 & ((1u << 16) - 1)) << 16) | ((1024 & ((1u << 16) - 1)) << 0));
                                }
                                ;
                            }
                            ;
                        }
                    else
                        if (pp_ld_s32(0x8012E608u) & 8)
                            {
                                t = t + (bottom - y);
                                {
                                    u32 _g = ({ u32 _t7 = 0x80149438u; u32 _o = pp_ld_u32(_t7); u32 _n = _o + 8; pp_st_u32(_t7, _n); _o; });
                                    pp_st_u32(_g + 0 /*Gfx.words*/ + 0 /*.w0*/, ((228 & ((1u << 8) - 1)) << 24) | (((u32)(right << 2) & ((1u << 12) - 1)) << 12) | (((u32)(bottom << 2) & ((1u << 12) - 1)) << 0));
                                    pp_st_u32(_g + 0 /*Gfx.words*/ + 4 /*.w1*/, ((0 & ((1u << 3) - 1)) << 24) | (((u32)(x << 2) & ((1u << 12) - 1)) << 12) | (((u32)(y << 2) & ((1u << 12) - 1)) << 0));
                                    {
                                        u32 _g = ({ u32 _t8 = 0x80149438u; u32 _o = pp_ld_u32(_t8); u32 _n = _o + 8; pp_st_u32(_t8, _n); _o; });
                                        pp_st_u32(_g + 0 /*Gfx.words*/ + 0 /*.w0*/, (225 & ((1u << 8) - 1)) << 24);
                                        pp_st_u32(_g + 0 /*Gfx.words*/ + 4 /*.w1*/, (((u32)(s << 5) & ((1u << 16) - 1)) << 16) | (((u32)(t << 5) & ((1u << 16) - 1)) << 0));
                                    }
                                    ;
                                    {
                                        u32 _g = ({ u32 _t9 = 0x80149438u; u32 _o = pp_ld_u32(_t9); u32 _n = _o + 8; pp_st_u32(_t9, _n); _o; });
                                        pp_st_u32(_g + 0 /*Gfx.words*/ + 0 /*.w0*/, (241 & ((1u << 8) - 1)) << 24);
                                        pp_st_u32(_g + 0 /*Gfx.words*/ + 4 /*.w1*/, ((4096 & ((1u << 16) - 1)) << 16) | (((u32)-1024 & ((1u << 16) - 1)) << 0));
                                    }
                                    ;
                                }
                                ;
                            }
                        else
                            {
                                {
                                    u32 _g = ({ u32 _t10 = 0x80149438u; u32 _o = pp_ld_u32(_t10); u32 _n = _o + 8; pp_st_u32(_t10, _n); _o; });
                                    pp_st_u32(_g + 0 /*Gfx.words*/ + 0 /*.w0*/, ((228 & ((1u << 8) - 1)) << 24) | (((u32)(right << 2) & ((1u << 12) - 1)) << 12) | (((u32)(bottom << 2) & ((1u << 12) - 1)) << 0));
                                    pp_st_u32(_g + 0 /*Gfx.words*/ + 4 /*.w1*/, ((0 & ((1u << 3) - 1)) << 24) | (((u32)(x << 2) & ((1u << 12) - 1)) << 12) | (((u32)(y << 2) & ((1u << 12) - 1)) << 0));
                                    {
                                        u32 _g = ({ u32 _t11 = 0x80149438u; u32 _o = pp_ld_u32(_t11); u32 _n = _o + 8; pp_st_u32(_t11, _n); _o; });
                                        pp_st_u32(_g + 0 /*Gfx.words*/ + 0 /*.w0*/, (225 & ((1u << 8) - 1)) << 24);
                                        pp_st_u32(_g + 0 /*Gfx.words*/ + 4 /*.w1*/, (((u32)(s << 5) & ((1u << 16) - 1)) << 16) | (((u32)(t << 5) & ((1u << 16) - 1)) << 0));
                                    }
                                    ;
                                    {
                                        u32 _g = ({ u32 _t12 = 0x80149438u; u32 _o = pp_ld_u32(_t12); u32 _n = _o + 8; pp_st_u32(_t12, _n); _o; });
                                        pp_st_u32(_g + 0 /*Gfx.words*/ + 0 /*.w0*/, (241 & ((1u << 8) - 1)) << 24);
                                        pp_st_u32(_g + 0 /*Gfx.words*/ + 4 /*.w1*/, ((4096 & ((1u << 16) - 1)) << 16) | ((1024 & ((1u << 16) - 1)) << 0));
                                    }
                                    ;
                                }
                                ;
                            }
            }
        else
            {
                height = bottom - y;
                if (pp_ld_s32(0x8012E608u) & 32768)
                    {
                        bottom = bottom + (height + 1);
                        step = 512;
                        offset = 16;
                    }
                else
                    {
                        step = 1024;
                        offset = 0;
                    }
                if ((pp_ld_s32(0x8012E608u) & 4) && (pp_ld_s32(0x8012E608u) & 8))
                    {
                        texture_edge = s + right;
                        s = texture_edge - x;
                        t = t + height;
                        {
                            u32 _g = ({ u32 _t13 = 0x80149438u; u32 _o = pp_ld_u32(_t13); u32 _n = _o + 8; pp_st_u32(_t13, _n); _o; });
                            pp_st_u32(_g + 0 /*Gfx.words*/ + 0 /*.w0*/, ((228 & ((1u << 8) - 1)) << 24) | (((u32)((right + 1) << 2) & ((1u << 12) - 1)) << 12) | (((u32)((bottom + 1) << 2) & ((1u << 12) - 1)) << 0));
                            pp_st_u32(_g + 0 /*Gfx.words*/ + 4 /*.w1*/, ((0 & ((1u << 3) - 1)) << 24) | (((u32)(x << 2) & ((1u << 12) - 1)) << 12) | (((u32)(y << 2) & ((1u << 12) - 1)) << 0));
                            {
                                u32 _g = ({ u32 _t14 = 0x80149438u; u32 _o = pp_ld_u32(_t14); u32 _n = _o + 8; pp_st_u32(_t14, _n); _o; });
                                pp_st_u32(_g + 0 /*Gfx.words*/ + 0 /*.w0*/, (225 & ((1u << 8) - 1)) << 24);
                                pp_st_u32(_g + 0 /*Gfx.words*/ + 4 /*.w1*/, (((u32)(s << 5) & ((1u << 16) - 1)) << 16) | (((u32)((t << 5) + offset) & ((1u << 16) - 1)) << 0));
                            }
                            ;
                            {
                                u32 _g = ({ u32 _t15 = 0x80149438u; u32 _o = pp_ld_u32(_t15); u32 _n = _o + 8; pp_st_u32(_t15, _n); _o; });
                                pp_st_u32(_g + 0 /*Gfx.words*/ + 0 /*.w0*/, (241 & ((1u << 8) - 1)) << 24);
                                pp_st_u32(_g + 0 /*Gfx.words*/ + 4 /*.w1*/, (((u32)-1024 & ((1u << 16) - 1)) << 16) | (((u32)-step & ((1u << 16) - 1)) << 0));
                            }
                            ;
                        }
                        ;
                    }
                else
                    if (pp_ld_s32(0x8012E608u) & 4)
                        {
                            texture_edge = s + right;
                            s = texture_edge - x;
                            {
                                u32 _g = ({ u32 _t16 = 0x80149438u; u32 _o = pp_ld_u32(_t16); u32 _n = _o + 8; pp_st_u32(_t16, _n); _o; });
                                pp_st_u32(_g + 0 /*Gfx.words*/ + 0 /*.w0*/, ((228 & ((1u << 8) - 1)) << 24) | (((u32)((right + 1) << 2) & ((1u << 12) - 1)) << 12) | (((u32)((bottom + 1) << 2) & ((1u << 12) - 1)) << 0));
                                pp_st_u32(_g + 0 /*Gfx.words*/ + 4 /*.w1*/, ((0 & ((1u << 3) - 1)) << 24) | (((u32)(x << 2) & ((1u << 12) - 1)) << 12) | (((u32)(y << 2) & ((1u << 12) - 1)) << 0));
                                {
                                    u32 _g = ({ u32 _t17 = 0x80149438u; u32 _o = pp_ld_u32(_t17); u32 _n = _o + 8; pp_st_u32(_t17, _n); _o; });
                                    pp_st_u32(_g + 0 /*Gfx.words*/ + 0 /*.w0*/, (225 & ((1u << 8) - 1)) << 24);
                                    pp_st_u32(_g + 0 /*Gfx.words*/ + 4 /*.w1*/, (((u32)(s << 5) & ((1u << 16) - 1)) << 16) | (((u32)(t << 5) & ((1u << 16) - 1)) << 0));
                                }
                                ;
                                {
                                    u32 _g = ({ u32 _t18 = 0x80149438u; u32 _o = pp_ld_u32(_t18); u32 _n = _o + 8; pp_st_u32(_t18, _n); _o; });
                                    pp_st_u32(_g + 0 /*Gfx.words*/ + 0 /*.w0*/, (241 & ((1u << 8) - 1)) << 24);
                                    pp_st_u32(_g + 0 /*Gfx.words*/ + 4 /*.w1*/, (((u32)-1024 & ((1u << 16) - 1)) << 16) | (((u32)step & ((1u << 16) - 1)) << 0));
                                }
                                ;
                            }
                            ;
                        }
                    else
                        if (pp_ld_s32(0x8012E608u) & 8)
                            {
                                t = t + height;
                                {
                                    u32 _g = ({ u32 _t19 = 0x80149438u; u32 _o = pp_ld_u32(_t19); u32 _n = _o + 8; pp_st_u32(_t19, _n); _o; });
                                    pp_st_u32(_g + 0 /*Gfx.words*/ + 0 /*.w0*/, ((228 & ((1u << 8) - 1)) << 24) | (((u32)((right + 1) << 2) & ((1u << 12) - 1)) << 12) | (((u32)((bottom + 1) << 2) & ((1u << 12) - 1)) << 0));
                                    pp_st_u32(_g + 0 /*Gfx.words*/ + 4 /*.w1*/, ((0 & ((1u << 3) - 1)) << 24) | (((u32)(x << 2) & ((1u << 12) - 1)) << 12) | (((u32)(y << 2) & ((1u << 12) - 1)) << 0));
                                    {
                                        u32 _g = ({ u32 _t20 = 0x80149438u; u32 _o = pp_ld_u32(_t20); u32 _n = _o + 8; pp_st_u32(_t20, _n); _o; });
                                        pp_st_u32(_g + 0 /*Gfx.words*/ + 0 /*.w0*/, (225 & ((1u << 8) - 1)) << 24);
                                        pp_st_u32(_g + 0 /*Gfx.words*/ + 4 /*.w1*/, (((u32)(s << 5) & ((1u << 16) - 1)) << 16) | (((u32)((t << 5) + offset) & ((1u << 16) - 1)) << 0));
                                    }
                                    ;
                                    {
                                        u32 _g = ({ u32 _t21 = 0x80149438u; u32 _o = pp_ld_u32(_t21); u32 _n = _o + 8; pp_st_u32(_t21, _n); _o; });
                                        pp_st_u32(_g + 0 /*Gfx.words*/ + 0 /*.w0*/, (241 & ((1u << 8) - 1)) << 24);
                                        pp_st_u32(_g + 0 /*Gfx.words*/ + 4 /*.w1*/, ((1024 & ((1u << 16) - 1)) << 16) | (((u32)-step & ((1u << 16) - 1)) << 0));
                                    }
                                    ;
                                }
                                ;
                            }
                        else
                            {
                                {
                                    u32 _g = ({ u32 _t22 = 0x80149438u; u32 _o = pp_ld_u32(_t22); u32 _n = _o + 8; pp_st_u32(_t22, _n); _o; });
                                    pp_st_u32(_g + 0 /*Gfx.words*/ + 0 /*.w0*/, ((228 & ((1u << 8) - 1)) << 24) | (((u32)((right + 1) << 2) & ((1u << 12) - 1)) << 12) | (((u32)((bottom + 1) << 2) & ((1u << 12) - 1)) << 0));
                                    pp_st_u32(_g + 0 /*Gfx.words*/ + 4 /*.w1*/, ((0 & ((1u << 3) - 1)) << 24) | (((u32)(x << 2) & ((1u << 12) - 1)) << 12) | (((u32)(y << 2) & ((1u << 12) - 1)) << 0));
                                    {
                                        u32 _g = ({ u32 _t23 = 0x80149438u; u32 _o = pp_ld_u32(_t23); u32 _n = _o + 8; pp_st_u32(_t23, _n); _o; });
                                        pp_st_u32(_g + 0 /*Gfx.words*/ + 0 /*.w0*/, (225 & ((1u << 8) - 1)) << 24);
                                        pp_st_u32(_g + 0 /*Gfx.words*/ + 4 /*.w1*/, (((u32)(s << 5) & ((1u << 16) - 1)) << 16) | (((u32)(t << 5) & ((1u << 16) - 1)) << 0));
                                    }
                                    ;
                                    {
                                        u32 _g = ({ u32 _t24 = 0x80149438u; u32 _o = pp_ld_u32(_t24); u32 _n = _o + 8; pp_st_u32(_t24, _n); _o; });
                                        pp_st_u32(_g + 0 /*Gfx.words*/ + 0 /*.w0*/, (241 & ((1u << 8) - 1)) << 24);
                                        pp_st_u32(_g + 0 /*Gfx.words*/ + 4 /*.w1*/, ((1024 & ((1u << 16) - 1)) << 16) | (((u32)step & ((1u << 16) - 1)) << 0));
                                    }
                                    ;
                                }
                                ;
                            }
            }
    }
}

PPRet pp_thunk_draw_tex_rect(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_draw_tex_rect((s32)a[0].v.i, (s32)a[1].v.i, (s32)a[2].v.i, (s32)a[3].v.i, (s32)a[4].v.i, (s32)a[5].v.i);
    return r;
}
const PPPortInfo pp_info_draw_tex_rect = { "draw_tex_rect", 0x80087110u, "iiiiii", 'v', 32, pp_thunk_draw_tex_rect, 'g' };

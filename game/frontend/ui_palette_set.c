/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : ui_palette_set
 *   ROM addr : 0x8008A148   size: 580 bytes   image: game (0x80086A50)
 *   subsystem: render
 *   source   : SFRush2049-decomp/src/blob/groups/gfx_modes/ui_palette_set.c (byte-matched; lock src/blob/groups/gfx_modes/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/frontend/ui_palette_set.c (see docs/058). */
#include "pp_rt.h"

void pp_ui_palette_set(u32 img, s32 mode, s32 pal, s32 bank);

/* ui_palette_set @ 0x8008A148: mechanically ported by port.py */
void pp_ui_palette_set(u32 img, s32 mode, s32 pal, s32 bank)
{
    {
        if (img == pp_ld_u32(0x8012E6D0u))
            {
                return;
            }
        if ((mode == 2 || mode == 5) && pal == 1)
            {
                {
                    {
                        u32 _g = ({ u32 _t1 = 0x80149438u; u32 _o = pp_ld_u32(_t1); u32 _n = _o + 8; pp_st_u32(_t1, _n); _o; });
                        pp_st_u32(_g + 0 /*.words*/ + 0 /*.w0*/, ((253 & (u32)((1 << 8) - 1)) << 24) | ((0 & (u32)((1 << 3) - 1)) << 21) | ((2 & (u32)((1 << 2) - 1)) << 19) | (((1 - 1) & (u32)((1 << 12) - 1)) << 0));
                        pp_st_u32(_g + 0 /*.words*/ + 4 /*.w1*/, img);
                    }
                    ;
                    {
                        u32 _g = ({ u32 _t2 = 0x80149438u; u32 _o = pp_ld_u32(_t2); u32 _n = _o + 8; pp_st_u32(_t2, _n); _o; });
                        pp_st_u32(_g + 0 /*.words*/ + 0 /*.w0*/, (232 & (u32)((1 << 8) - 1)) << 24);
                        pp_st_u32(_g + 0 /*.words*/ + 4 /*.w1*/, 0);
                    }
                    ;
                    {
                        u32 _g = ({ u32 _t3 = 0x80149438u; u32 _o = pp_ld_u32(_t3); u32 _n = _o + 8; pp_st_u32(_t3, _n); _o; });
                        pp_st_u32(_g + 0 /*.words*/ + 0 /*.w0*/, ((245 & (u32)((1 << 8) - 1)) << 24) | ((0 & (u32)((1 << 3) - 1)) << 21) | ((0 & (u32)((1 << 2) - 1)) << 19) | ((0 & (u32)((1 << 9) - 1)) << 9) | ((256 & (u32)((1 << 9) - 1)) << 0));
                        pp_st_u32(_g + 0 /*.words*/ + 4 /*.w1*/, ((7 & (u32)((1 << 3) - 1)) << 24) | ((0 & (u32)((1 << 4) - 1)) << 20) | ((0 & (u32)((1 << 2) - 1)) << 18) | ((0 & (u32)((1 << 4) - 1)) << 14) | ((0 & (u32)((1 << 4) - 1)) << 10) | ((0 & (u32)((1 << 2) - 1)) << 8) | ((0 & (u32)((1 << 4) - 1)) << 4) | ((0 & (u32)((1 << 4) - 1)) << 0));
                    }
                    ;
                    {
                        u32 _g = ({ u32 _t4 = 0x80149438u; u32 _o = pp_ld_u32(_t4); u32 _n = _o + 8; pp_st_u32(_t4, _n); _o; });
                        pp_st_u32(_g + 0 /*.words*/ + 0 /*.w0*/, (230 & (u32)((1 << 8) - 1)) << 24);
                        pp_st_u32(_g + 0 /*.words*/ + 4 /*.w1*/, 0);
                    }
                    ;
                    {
                        u32 _g = ({ u32 _t5 = 0x80149438u; u32 _o = pp_ld_u32(_t5); u32 _n = _o + 8; pp_st_u32(_t5, _n); _o; });
                        pp_st_u32(_g + 0 /*.words*/ + 0 /*.w0*/, (240 & (u32)((1 << 8) - 1)) << 24);
                        pp_st_u32(_g + 0 /*.words*/ + 4 /*.w1*/, ((7 & (u32)((1 << 3) - 1)) << 24) | ((255 & (u32)((1 << 10) - 1)) << 14));
                    }
                    ;
                    {
                        u32 _g = ({ u32 _t6 = 0x80149438u; u32 _o = pp_ld_u32(_t6); u32 _n = _o + 8; pp_st_u32(_t6, _n); _o; });
                        pp_st_u32(_g + 0 /*.words*/ + 0 /*.w0*/, (231 & (u32)((1 << 8) - 1)) << 24);
                        pp_st_u32(_g + 0 /*.words*/ + 4 /*.w1*/, 0);
                    }
                    ;
                }
                ;
            }
        else
            if (mode == 2 && pal == 0)
                {
                    {
                        {
                            u32 _g = ({ u32 _t7 = 0x80149438u; u32 _o = pp_ld_u32(_t7); u32 _n = _o + 8; pp_st_u32(_t7, _n); _o; });
                            pp_st_u32(_g + 0 /*.words*/ + 0 /*.w0*/, ((253 & (u32)((1 << 8) - 1)) << 24) | ((0 & (u32)((1 << 3) - 1)) << 21) | ((2 & (u32)((1 << 2) - 1)) << 19) | (((1 - 1) & (u32)((1 << 12) - 1)) << 0));
                            pp_st_u32(_g + 0 /*.words*/ + 4 /*.w1*/, img);
                        }
                        ;
                        {
                            u32 _g = ({ u32 _t8 = 0x80149438u; u32 _o = pp_ld_u32(_t8); u32 _n = _o + 8; pp_st_u32(_t8, _n); _o; });
                            pp_st_u32(_g + 0 /*.words*/ + 0 /*.w0*/, (232 & (u32)((1 << 8) - 1)) << 24);
                            pp_st_u32(_g + 0 /*.words*/ + 4 /*.w1*/, 0);
                        }
                        ;
                        {
                            u32 _g = ({ u32 _t9 = 0x80149438u; u32 _o = pp_ld_u32(_t9); u32 _n = _o + 8; pp_st_u32(_t9, _n); _o; });
                            pp_st_u32(_g + 0 /*.words*/ + 0 /*.w0*/, ((245 & (u32)((1 << 8) - 1)) << 24) | ((0 & (u32)((1 << 3) - 1)) << 21) | ((0 & (u32)((1 << 2) - 1)) << 19) | ((0 & (u32)((1 << 9) - 1)) << 9) | (((u32)(256 + (bank & 15) * 16) & ((1 << 9) - 1)) << 0));
                            pp_st_u32(_g + 0 /*.words*/ + 4 /*.w1*/, ((7 & (u32)((1 << 3) - 1)) << 24) | ((0 & (u32)((1 << 4) - 1)) << 20) | ((0 & (u32)((1 << 2) - 1)) << 18) | ((0 & (u32)((1 << 4) - 1)) << 14) | ((0 & (u32)((1 << 4) - 1)) << 10) | ((0 & (u32)((1 << 2) - 1)) << 8) | ((0 & (u32)((1 << 4) - 1)) << 4) | ((0 & (u32)((1 << 4) - 1)) << 0));
                        }
                        ;
                        {
                            u32 _g = ({ u32 _t10 = 0x80149438u; u32 _o = pp_ld_u32(_t10); u32 _n = _o + 8; pp_st_u32(_t10, _n); _o; });
                            pp_st_u32(_g + 0 /*.words*/ + 0 /*.w0*/, (230 & (u32)((1 << 8) - 1)) << 24);
                            pp_st_u32(_g + 0 /*.words*/ + 4 /*.w1*/, 0);
                        }
                        ;
                        {
                            u32 _g = ({ u32 _t11 = 0x80149438u; u32 _o = pp_ld_u32(_t11); u32 _n = _o + 8; pp_st_u32(_t11, _n); _o; });
                            pp_st_u32(_g + 0 /*.words*/ + 0 /*.w0*/, (240 & (u32)((1 << 8) - 1)) << 24);
                            pp_st_u32(_g + 0 /*.words*/ + 4 /*.w1*/, ((7 & (u32)((1 << 3) - 1)) << 24) | ((15 & (u32)((1 << 10) - 1)) << 14));
                        }
                        ;
                        {
                            u32 _g = ({ u32 _t12 = 0x80149438u; u32 _o = pp_ld_u32(_t12); u32 _n = _o + 8; pp_st_u32(_t12, _n); _o; });
                            pp_st_u32(_g + 0 /*.words*/ + 0 /*.w0*/, (231 & (u32)((1 << 8) - 1)) << 24);
                            pp_st_u32(_g + 0 /*.words*/ + 4 /*.w1*/, 0);
                        }
                        ;
                    }
                    ;
                }
            else
                if (mode == 4 || mode == 3)
                    {
                        {
                            u32 _g = ({ u32 _t13 = 0x80149438u; u32 _o = pp_ld_u32(_t13); u32 _n = _o + 8; pp_st_u32(_t13, _n); _o; });
                            pp_st_u32(_g + 0 /*.words*/ + 0 /*.w0*/, ((250 & (u32)((1 << 8) - 1)) << 24) | ((0 & (u32)((1 << 8) - 1)) << 8) | ((0 & (u32)((1 << 8) - 1)) << 0));
                            pp_st_u32(_g + 0 /*.words*/ + 4 /*.w1*/, ((pp_ld_u8(img + 0 * 1u) & (u32)((1 << 8) - 1)) << 24) | ((pp_ld_u8(img + 1 * 1u) & (u32)((1 << 8) - 1)) << 16) | ((pp_ld_u8(img + 2 * 1u) & (u32)((1 << 8) - 1)) << 8) | ((pp_ld_u8(img + 3 * 1u) & (u32)((1 << 8) - 1)) << 0));
                        }
                        ;
                        {
                            u32 _g = ({ u32 _t14 = 0x80149438u; u32 _o = pp_ld_u32(_t14); u32 _n = _o + 8; pp_st_u32(_t14, _n); _o; });
                            pp_st_u32(_g + 0 /*.words*/ + 0 /*.w0*/, (251 & (u32)((1 << 8) - 1)) << 24);
                            pp_st_u32(_g + 0 /*.words*/ + 4 /*.w1*/, ((pp_ld_u8(img + 4 * 1u) & (u32)((1 << 8) - 1)) << 24) | ((pp_ld_u8(img + 5 * 1u) & (u32)((1 << 8) - 1)) << 16) | ((pp_ld_u8(img + 6 * 1u) & (u32)((1 << 8) - 1)) << 8) | ((pp_ld_u8(img + 7 * 1u) & (u32)((1 << 8) - 1)) << 0));
                        }
                        ;
                    }
        pp_st_u32(0x8012E6D0u, img);
    }
}

PPRet pp_thunk_ui_palette_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_ui_palette_set(a[0].v.i, (s32)a[1].v.i, (s32)a[2].v.i, (s32)a[3].v.i);
    return r;
}
const PPPortInfo pp_info_ui_palette_set = { "ui_palette_set", 0x8008A148u, "iiii", 'v', 32, pp_thunk_ui_palette_set, 'g' };

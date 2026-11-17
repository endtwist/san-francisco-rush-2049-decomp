/*
 * ui_draw_flags_set — sets bits of the 2D draw flag word and emits the matching RDP modes.
 *
 * Sets the bits of mask in 0x8012E608; the 0x4000 bit also appends a combiner command and resets the cached draw mode, and the 0x10 and 0x20 bits switch the
 * draw mode through ui_draw_mode_set.
 *
 * ROM: 0x800878E0 (296 bytes)
 */
#include "pp_rt.h"

void pp_ui_draw_flags_set(u32 mask);

void pp_ui_draw_flags_set(u32 mask)
{
    {
        if ((pp_ld_u32(0x8012E608u) & mask) != mask)
            {
                pp_st_u32(0x8012E608u, pp_ld_u32(0x8012E608u) | mask);
                if (mask & 16384)
                    {
                        {
                            u32 _g = ({ u32 _t2 = 0x80149438u; u32 _o = pp_ld_u32(_t2); u32 _n = _o + 8; pp_st_u32(_t2, _n); _o; });
                            pp_st_u32(_g + 0 /*.words*/ + 0 /*.w0*/, ((252 & (u32)((1 << 8) - 1)) << 24) | ((16777215 & (u32)((1 << 24) - 1)) << 0));
                            pp_st_u32(_g + 0 /*.words*/ + 4 /*.w1*/, 4294833915u);
                        }
                        ;
                        if (pp_ld_s32(0x8014A248u) <= 0 || pp_ld_s32(0x8014A248u) >= 4)
                            {
                                {
                                    u32 _g = ({ u32 _t3 = 0x80149438u; u32 _o = pp_ld_u32(_t3); u32 _n = _o + 8; pp_st_u32(_t3, _n); _o; });
                                    pp_st_u32(_g + 0 /*.words*/ + 0 /*.w0*/, ((227 & (u32)((1 << 8) - 1)) << 24) | (((32 - 20 - 2) & (u32)((1 << 8) - 1)) << 8) | (((2 - 1) & (u32)((1 << 8) - 1)) << 0));
                                    pp_st_u32(_g + 0 /*.words*/ + 4 /*.w1*/, 0 << 20);
                                }
                                ;
                            }
                        pp_st_s32(0x8014A248u, -1);
                    }
                if (mask & 1)
                    {
                        {
                            u32 _g = ({ u32 _t4 = 0x80149438u; u32 _o = pp_ld_u32(_t4); u32 _n = _o + 8; pp_st_u32(_t4, _n); _o; });
                            pp_st_u32(_g + 0 /*.words*/ + 0 /*.w0*/, ((226 & (u32)((1 << 8) - 1)) << 24) | (((32 - 0 - 2) & (u32)((1 << 8) - 1)) << 8) | (((2 - 1) & (u32)((1 << 8) - 1)) << 0));
                            pp_st_u32(_g + 0 /*.words*/ + 4 /*.w1*/, 1 << 0);
                        }
                        ;
                    }
                if (mask & 16)
                    {
                        {
                            u32 _g = ({ u32 _t5 = 0x80149438u; u32 _o = pp_ld_u32(_t5); u32 _n = _o + 8; pp_st_u32(_t5, _n); _o; });
                            pp_st_u32(_g + 0 /*.words*/ + 0 /*.w0*/, ((226 & (u32)((1 << 8) - 1)) << 24) | (((32 - 2 - 1) & (u32)((1 << 8) - 1)) << 8) | (((1 - 1) & (u32)((1 << 8) - 1)) << 0));
                            pp_st_u32(_g + 0 /*.words*/ + 4 /*.w1*/, 1 << 2);
                        }
                        ;
                        pp_call_v(0x80086A50u, "i", "ui_draw_mode_set", 1, pp_ai((u32)pp_ld_s32(0x8014A248u)));
                    }
                if (mask & 32)
                    {
                        pp_call_v(0x80086A50u, "i", "ui_draw_mode_set", 1, pp_ai((u32)pp_ld_s32(0x8014A248u)));
                    }
            }
    }
}

PPRet pp_thunk_ui_draw_flags_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_ui_draw_flags_set(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_ui_draw_flags_set = { "ui_draw_flags_set", 0x800878E0u, "i", 'v', 32, pp_thunk_ui_draw_flags_set, 'g' };

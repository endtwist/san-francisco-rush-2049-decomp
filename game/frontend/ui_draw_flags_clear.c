/*
 * ui_draw_flags_clear — clears bits of the 2D draw flag word and emits the matching RDP modes.
 *
 * Clears the bits of mask in 0x8012E608; clearing bit 1 appends an RDP mode command and the 0x10 and 0x20 bits go through ui_draw_mode_set.
 *
 * ROM: 0x8008705C (180 bytes)
 */
#include "pp_rt.h"

void pp_ui_draw_flags_clear(u32 mask);

void pp_ui_draw_flags_clear(u32 mask)
{
    {
        if (pp_ld_u32(0x8012E608u) & mask)
            {
                pp_st_u32(0x8012E608u, pp_ld_u32(0x8012E608u) & ~mask);
                if (mask & 1)
                    {
                        {
                            u32 _g = ({ u32 _t2 = 0x80149438u; u32 _o = pp_ld_u32(_t2); u32 _n = _o + 8; pp_st_u32(_t2, _n); _o; });
                            pp_st_u32(_g + 0 /*.words*/ + 0 /*.w0*/, ((226 & (u32)((1 << 8) - 1)) << 24) | (((32 - 0 - 2) & (u32)((1 << 8) - 1)) << 8) | (((2 - 1) & (u32)((1 << 8) - 1)) << 0));
                            pp_st_u32(_g + 0 /*.words*/ + 4 /*.w1*/, 0 << 0);
                        }
                        ;
                    }
                if (mask & 16)
                    {
                        {
                            u32 _g = ({ u32 _t3 = 0x80149438u; u32 _o = pp_ld_u32(_t3); u32 _n = _o + 8; pp_st_u32(_t3, _n); _o; });
                            pp_st_u32(_g + 0 /*.words*/ + 0 /*.w0*/, ((226 & (u32)((1 << 8) - 1)) << 24) | (((32 - 2 - 1) & (u32)((1 << 8) - 1)) << 8) | (((1 - 1) & (u32)((1 << 8) - 1)) << 0));
                            pp_st_u32(_g + 0 /*.words*/ + 4 /*.w1*/, 0 << 2);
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

PPRet pp_thunk_ui_draw_flags_clear(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_ui_draw_flags_clear(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_ui_draw_flags_clear = { "ui_draw_flags_clear", 0x8008705Cu, "i", 'v', 32, pp_thunk_ui_draw_flags_clear, 'g' };

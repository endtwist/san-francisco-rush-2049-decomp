/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_8008705C
 *   ROM addr : 0x8008705C   size: 180 bytes   image: game (0x80086A50)
 *   subsystem: render
 *   source   : SFRush2049-decomp/src/blob/groups/gfx_modes/modes.c (byte-matched; lock src/blob/groups/gfx_modes/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/frontend/func_8008705C.c (see docs/058). */
#include "pp_rt.h"

void pp_func_8008705C(u32 mask);

/* func_8008705C @ 0x8008705C: mechanically ported by port.py */
void pp_func_8008705C(u32 mask)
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
                        pp_call_v(0x80086A50u, "i", "func_80086A50", 1, pp_ai((u32)pp_ld_s32(0x8014A248u)));
                    }
                if (mask & 32)
                    {
                        pp_call_v(0x80086A50u, "i", "func_80086A50", 1, pp_ai((u32)pp_ld_s32(0x8014A248u)));
                    }
            }
    }
}

PPRet pp_thunk_func_8008705C(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_8008705C(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_8008705C = { "func_8008705C", 0x8008705Cu, "i", 'v', 32, pp_thunk_func_8008705C, 'g' };

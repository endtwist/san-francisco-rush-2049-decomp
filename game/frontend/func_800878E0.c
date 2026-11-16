/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800878E0
 *   ROM addr : 0x800878E0   size: 296 bytes   image: game (0x80086A50)
 *   subsystem: render
 *   source   : SFRush2049-decomp/src/blob/groups/gfx_modes/modes.c (byte-matched; lock src/blob/groups/gfx_modes/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800878E0.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800878E0(u32 mask);

/* func_800878E0 @ 0x800878E0: mechanically ported by port.py */
void pp_func_800878E0(u32 mask)
{
    {
        if ((((pp_ld_u32(0x8012E608u) & mask)) != mask))
            {
                ({ u32 _t1 = 0x8012E608u; pp_st_u32(_t1, (u32)((u32)pp_ld_u32(_t1) | (u32)(mask))); });
                if ((mask & ((u32)(16384))))
                    {
                        {
                            u32 _g = (u32)(((u32)((({ u32 _t2 = 0x80149438u; u32 _o = pp_ld_u32(_t2); u32 _n = (u32)(_o + 8); pp_st_u32(_t2, _n); _o; })))));
                            pp_st_u32(((_g + 0 /*.words*/) + 0 /*.w0*/), ((((u32)(((((((u32)((252))) & ((u32)(((((1 << (8))) - 1)))))) << (24)))))) | (((u32)(((((((u32)((16777215))) & ((u32)(((((1 << (24))) - 1)))))) << (0))))))));
                            pp_st_u32(((_g + 0 /*.words*/) + 4 /*.w1*/), ((u32)((4294833915u))));
                        }
                        ;
                        if (((pp_ld_s32(0x8014A248u) <= 0) || (pp_ld_s32(0x8014A248u) >= 4)))
                            {
                                {
                                    u32 _g = (u32)(((u32)((({ u32 _t3 = 0x80149438u; u32 _o = pp_ld_u32(_t3); u32 _n = (u32)(_o + 8); pp_st_u32(_t3, _n); _o; })))));
                                    pp_st_u32(((_g + 0 /*.words*/) + 0 /*.w0*/), ((((((u32)(((((((u32)((227))) & ((u32)(((((1 << (8))) - 1)))))) << (24)))))) | (((u32)(((((((u32)((((32 - (20)) - (2))))) & ((u32)(((((1 << (8))) - 1)))))) << (8))))))) | (((u32)(((((((u32)((((2) - 1)))) & ((u32)(((((1 << (8))) - 1)))))) << (0)))))))));
                                    pp_st_u32(((_g + 0 /*.words*/) + 4 /*.w1*/), ((u32)((((0 << 20))))));
                                }
                                ;
                            }
                        pp_st_s32(0x8014A248u, (-1));
                    }
                if ((mask & ((u32)(1))))
                    {
                        {
                            u32 _g = (u32)(((u32)((({ u32 _t4 = 0x80149438u; u32 _o = pp_ld_u32(_t4); u32 _n = (u32)(_o + 8); pp_st_u32(_t4, _n); _o; })))));
                            pp_st_u32(((_g + 0 /*.words*/) + 0 /*.w0*/), ((((((u32)(((((((u32)((226))) & ((u32)(((((1 << (8))) - 1)))))) << (24)))))) | (((u32)(((((((u32)((((32 - (0)) - (2))))) & ((u32)(((((1 << (8))) - 1)))))) << (8))))))) | (((u32)(((((((u32)((((2) - 1)))) & ((u32)(((((1 << (8))) - 1)))))) << (0)))))))));
                            pp_st_u32(((_g + 0 /*.words*/) + 4 /*.w1*/), ((u32)((((1 << 0))))));
                        }
                        ;
                    }
                if ((mask & ((u32)(16))))
                    {
                        {
                            u32 _g = (u32)(((u32)((({ u32 _t5 = 0x80149438u; u32 _o = pp_ld_u32(_t5); u32 _n = (u32)(_o + 8); pp_st_u32(_t5, _n); _o; })))));
                            pp_st_u32(((_g + 0 /*.words*/) + 0 /*.w0*/), ((((((u32)(((((((u32)((226))) & ((u32)(((((1 << (8))) - 1)))))) << (24)))))) | (((u32)(((((((u32)((((32 - (2)) - (1))))) & ((u32)(((((1 << (8))) - 1)))))) << (8))))))) | (((u32)(((((((u32)((((1) - 1)))) & ((u32)(((((1 << (8))) - 1)))))) << (0)))))))));
                            pp_st_u32(((_g + 0 /*.words*/) + 4 /*.w1*/), ((u32)((((1 << 2))))));
                        }
                        ;
                        pp_call_v(0x80086A50u, "i", "func_80086A50", 1, pp_ai((u32)(pp_ld_s32(0x8014A248u))));
                    }
                if ((mask & ((u32)(32))))
                    {
                        pp_call_v(0x80086A50u, "i", "func_80086A50", 1, pp_ai((u32)(pp_ld_s32(0x8014A248u))));
                    }
            }
    }
}

PPRet pp_thunk_func_800878E0(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800878E0((u32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_800878E0 = { "func_800878E0", 0x800878E0u, "i", 'v', 32, pp_thunk_func_800878E0, 'g' };

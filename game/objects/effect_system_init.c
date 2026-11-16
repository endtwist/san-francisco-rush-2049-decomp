/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : effect_system_init
 *   ROM addr : 0x800C3614   size: 140 bytes   image: game (0x80086A50)
 *   subsystem: effects
 *   source   : SFRush2049-decomp/src/blob/effect_system_init.c (byte-matched; lock src/blob/effect_system_init.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/effect_system_init.c (see docs/058). */
#include "pp_rt.h"

void pp_effect_system_init(void);

/* effect_system_init @ 0x800C3614: mechanically ported by port.py */
void pp_effect_system_init(void)
{
    {
        u32 p;
        pp_call_i(0x80002790u, "iii", "memset", 3, pp_ai((u32)(((u32)(0x80152038u)))), pp_ai((u32)(0)), pp_ai((u32)(480u)));
        do
            {
                (p = (u32)(((u32)(0x801569B8u))));
                do
                    {
                        pp_call_i(0x80002790u, "iii", "memset", 3, pp_ai((u32)(((u32)(p)))), pp_ai((u32)(0)), pp_ai((u32)(124u)));
                        ({ u32 _t1 = (((u32)(p))); pp_st_s32(_t1, (s32)((s32)pp_ld_s32(_t1) | (s32)(352321536))); });
                        (p += (u32)(124) * 1u);
                    }
                while ((p != (((u32)(0x80156BA8u)))));
            }
        while (0);
        pp_st_f32(0x8016139Cu, 0x0.0p+0f);
        pp_st_s32(0x80152738u, 0);
    }
}

PPRet pp_thunk_effect_system_init(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_effect_system_init();
    return r;
}
const PPPortInfo pp_info_effect_system_init = { "effect_system_init", 0x800C3614u, "", 'v', 32, pp_thunk_effect_system_init, 'g' };

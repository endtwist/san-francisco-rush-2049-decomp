/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : effect_spawn
 *   ROM addr : 0x800EE820   size: 108 bytes   image: game (0x80086A50)
 *   subsystem: effects
 *   source   : SFRush2049-decomp/src/blob/effect_spawn.c (byte-matched; lock src/blob/effect_spawn.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/effect_spawn.c (see docs/058). */
#include "pp_rt.h"

void pp_effect_spawn(void);

/* effect_spawn @ 0x800EE820: mechanically ported by port.py */
void pp_effect_spawn(void)
{
    {
        u32 var_s0;
        pp_call_v(0x800E7038u, "", "func_800E7038", 0);
        pp_call_v(0x800C77C4u, "i", "func_800C77C4", 1, pp_ai((u32)(((u32)(0x8013C228u)))));
        do
            {
                (var_s0 = (u32)(((u32)(0x8013C068u))));
                do
                    {
                        ((s32)pp_call_i(0x80007C68u, "iii", "memcpy", 3, pp_ai((u32)(var_s0)), pp_ai((u32)(0x8013C228u)), pp_ai((u32)(10))));
                        (var_s0 += (u32)(10) * 1u);
                    }
                while ((var_s0 != ((u32)(((u32)(0x8013C090u))))));
            }
        while (0);
    }
}

PPRet pp_thunk_effect_spawn(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_effect_spawn();
    return r;
}
const PPPortInfo pp_info_effect_spawn = { "effect_spawn", 0x800EE820u, "", 'v', 32, pp_thunk_effect_spawn, 'g' };

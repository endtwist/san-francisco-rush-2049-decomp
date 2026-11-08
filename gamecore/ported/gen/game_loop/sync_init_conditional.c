/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : sync_init_conditional
 *   ROM addr : 0x800EE7BC   size: 100 bytes   image: game (0x80086A50)
 *   subsystem: game_loop
 *   source   : SFRush2049-decomp/src/blob/sync_init_conditional.c (byte-matched; lock src/blob/sync_init_conditional.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/sync_init_conditional.c (see docs/058). */
#include "pp_rt.h"

void pp_sync_init_conditional(void);

/* sync_init_conditional @ 0x800EE7BC: mechanically ported by port.py */
void pp_sync_init_conditional(void)
{
    {
        s8 initialized = (s8)(((s8)(1)));
        if ((!pp_ld_s8(0x801147C0u)))
            {
                pp_st_s8(0x801147C0u, initialized);
                pp_call_v(0x80006A00u, "iii", "osCreateMesgQueue", 3, pp_ai((u32)(0x801461D0u)), pp_ai((u32)(0x801461FCu)), pp_ai((u32)(1)));
                ((s32)pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai((u32)(0x801461D0u)), pp_ai((u32)(((u32)(0)))), pp_ai((u32)(0))));
            }
        pp_st_s8(0x80149DA0u, ((s8)((-1))));
    }
}

PPRet pp_thunk_sync_init_conditional(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_sync_init_conditional();
    return r;
}
const PPPortInfo pp_info_sync_init_conditional = { "sync_init_conditional", 0x800EE7BCu, "", 'v', 32, pp_thunk_sync_init_conditional, 'g' };

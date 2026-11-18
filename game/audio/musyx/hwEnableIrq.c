/*
 * hwEnableIrq — MusyX hardware layer: releases the engine lock (nestable).
 *
 * Decrements the nesting counter at 0x8002C5DC; when it reaches 0 the token
 * is sent back to the queue at 0x80038368. Does nothing if the counter is
 * already 0.
 *
 * ROM: 0x800145DC (72 bytes)
 */
#include "pp_rt.h"
#include "state.h"
#include "rom_calls.h"

void pp_hwEnableIrq(void);

void pp_hwEnableIrq(void)
{
    {
        if (LD(g_hw.engine_lock_depth) > 0)
            {
                if (({ u32 _t1 = 0x8002C5DCu; s32 _o = pp_ld_s32(_t1); s32 _n = _o - 1; pp_st_s32(_t1, _n); _n; }) == 0)
                    {
                        rom_osSendMesg(0x80038368u, 0, 0);
                    }
            }
    }
}

PPRet pp_thunk_hwEnableIrq(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_hwEnableIrq();
    return r;
}
const PPPortInfo pp_info_hwEnableIrq = { "hwEnableIrq", 0x800145DCu, "", 'v', 32, pp_thunk_hwEnableIrq, 'g' };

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
#include "musyx_os.h"
#include "native/types.h"

void pp_hwEnableIrq(void);

void pp_hwEnableIrq(void)
{
    {
        if (hw_8002C5DC.engine_lock_depth > 0)
            {
                if (--hw_8002C5DC.engine_lock_depth == 0)
                    {
                        osSendMesg(&hw_lock_queue, NULL, OS_MESG_NOBLOCK);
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

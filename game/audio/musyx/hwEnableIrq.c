/*
 * hwEnableIrq — MusyX hardware layer: releases the engine lock (nestable).
 *
 * Decrements the nesting counter (hw_engine_lock.engine_lock_depth); when it
 * reaches 0 the token is sent back to hw_lock_queue. Does nothing if the
 * counter is already 0.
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
        if (hw_engine_lock.engine_lock_depth > 0)
            {
                if (--hw_engine_lock.engine_lock_depth == 0)
                    {
                        osSendMesg(&hw_lock_queue, NULL, OS_MESG_NOBLOCK);
                    }
            }
    }
}

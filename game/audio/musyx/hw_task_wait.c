/*
 * hw_task_wait — MusyX hardware layer: waits for the audio task.
 *
 * If a task is pending (0x800382CD), calls the wait callback at 0x80038004,
 * yields the thread and clears the flag.
 *
 * ROM: 0x800118C0 (80 bytes)
 */
#include "pp_rt.h"

void pp_hw_task_wait(void);

void pp_hw_task_wait(void)
{
    {
        if (pp_ld_u8(0x800382CDu) != 0)
            {
                pp_call_v(pp_ld_u32(0x80038004u), "", "indirect", 0);
                pp_call_v(0x80010110u, "", "osYieldThread", 0);
                pp_st_u8(0x800382CDu, 0);
            }
    }
}

PPRet pp_thunk_hw_task_wait(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_hw_task_wait();
    return r;
}
const PPPortInfo pp_info_hw_task_wait = { "hw_task_wait", 0x800118C0u, "", 'v', 32, pp_thunk_hw_task_wait, 'g' };

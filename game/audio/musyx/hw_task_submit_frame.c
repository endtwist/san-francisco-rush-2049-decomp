/*
 * hw_task_submit_frame — MusyX hardware layer: submits the current frame
 * buffer (0x800382D0) with its block count as an audio task.
 *
 * ROM: 0x800119E0 (48 bytes)
 */
#include "pp_rt.h"

void pp_hw_task_submit_frame(void);

void pp_hw_task_submit_frame(void)
{
    {
        pp_call_v(0x80011910u, "ii", "hw_task_submit", 2, pp_ai(pp_ld_u32(0x800382D0u)), pp_ai(pp_ld_u16(pp_ld_u32(0x800382D4u))));
    }
}

PPRet pp_thunk_hw_task_submit_frame(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_hw_task_submit_frame();
    return r;
}
const PPPortInfo pp_info_hw_task_submit_frame = { "hw_task_submit_frame", 0x800119E0u, "", 'v', 32, pp_thunk_hw_task_submit_frame, 'g' };

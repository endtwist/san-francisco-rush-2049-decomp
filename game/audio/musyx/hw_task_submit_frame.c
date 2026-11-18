/*
 * hw_task_submit_frame — MusyX hardware layer: submits the current frame
 * buffer (0x800382D0) with its block count as an audio task.
 *
 * ROM: 0x800119E0 (48 bytes)
 */
#include "pp_rt.h"
#include "state.h"
#include "rom_calls.h"

void pp_hw_task_submit_frame(void);

void pp_hw_task_submit_frame(void)
{
    {
        hw_task_submit(LD(g_hw.sfd_current), pp_ld_u16(LD(g_hw.sfd_used_ptr)));
    }
}

PPRet pp_thunk_hw_task_submit_frame(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_hw_task_submit_frame();
    return r;
}
const PPPortInfo pp_info_hw_task_submit_frame = { "hw_task_submit_frame", 0x800119E0u, "", 'v', 32, pp_thunk_hw_task_submit_frame, 'g' };

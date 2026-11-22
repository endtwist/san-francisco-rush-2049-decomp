/*
 * hw_task_submit_frame — MusyX hardware layer: submits the current frame
 * buffer (0x800382D0) with its block count as an audio task.
 *
 * ROM: 0x800119E0 (48 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "musyx_native.h"
#include "rom_calls.h"
void pp_hw_task_submit(const AudioBlock *commands, u16 count);

void pp_hw_task_submit_frame(void);

/* Hands the current command buffer and the number of blocks built in it (the halfword sfd_used_ptr points at) to the task submit */
void pp_hw_task_submit_frame(void)
{
    pp_hw_task_submit(hw.sfd_current, *hw.sfd_used_ptr);
}

PPRet pp_thunk_hw_task_submit_frame(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_hw_task_submit_frame();
    return r;
}
const PPPortInfo pp_info_hw_task_submit_frame = { "hw_task_submit_frame", 0x800119E0u, "", 'v', 32, pp_thunk_hw_task_submit_frame, 'g' };

/*
 * hw_task_submit_frame — MusyX hardware layer: submits the current frame
 * buffer (hw.sfd_current) with its block count as an audio task.
 *
 * ROM: 0x800119E0 (48 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "musyx_native.h"
void pp_hw_task_submit(const AudioBlock *commands, u16 count);

void pp_hw_task_submit_frame(void);

/* Hands the current command buffer and the number of blocks built in it (the halfword sfd_used_ptr points at) to the task submit */
void pp_hw_task_submit_frame(void)
{
    pp_hw_task_submit(hw.sfd_current, *hw.sfd_used_ptr);
}

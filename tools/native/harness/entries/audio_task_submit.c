/*
 * audio_task_submit -- hand entry of the harness (tools/native/harness/entries/README).
 *
 * The original's argument is the address of the OSTask it copies into the scheduler's audio task record; it is always the hardware layer's task
 * (hw_task_submit, 0x800382F8), whose words are the members hw.task_* natively, which the function reads: the argument is not passed on.
 */
#include "../tools/native/harness/nat_thunk.h"

void audio_task_submit(void);

static PPRet dc_thunk_audio_task_submit(const PPArg *a)
{
    PPRet r;

    (void)a;
    memset(&r, 0, sizeof r);
    audio_task_submit();
    return r;
}
const PPPortInfo dc_info_audio_task_submit = { "audio_task_submit", 0x8010FBE0u, "i", 'v', 32, dc_thunk_audio_task_submit, 'g' };

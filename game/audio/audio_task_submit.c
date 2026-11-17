/*
 * audio_task_submit — queues a 64-byte audio task on the scheduler.
 *
 * Fills the scheduler task record at 0x80155238: next = 0, type = 2, reply
 * queue = 0x80152750 and reply message = 0. The 64-byte OSTask passed in is
 * copied to 0x80155248, then the record is sent to the scheduler task queue
 * 0x8002E960 and the message 670 (0x29E) to queue 0x8002E928, both blocking.
 *
 * ROM: 0x8010FBE0 (128 bytes)
 */
#include "pp_rt.h"
#include "rom_calls.h"

void pp_audio_task_submit(u32 task);

void pp_audio_task_submit(u32 task)
{
    {
        pp_st_u32(0x80155238u + 0 /*OSScTask_s.next*/, 0);
        pp_st_u32(0x80155288u, 0x80152750u);
        pp_st_u32(0x8015528Cu, 0);
        pp_st_u32(0x80155240u, 2);
        rom_memcpy(0x80155248u, task, 64u);
        rom_osSendMesg(0x8002E960u, 0x80155238u, 1);
        rom_osSendMesg(0x8002E928u, 670, 1);
    }
}

PPRet pp_thunk_audio_task_submit(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_audio_task_submit(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_audio_task_submit = { "audio_task_submit", 0x8010FBE0u, "i", 'v', 32, pp_thunk_audio_task_submit, 'g' };

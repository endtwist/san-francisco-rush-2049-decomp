/* wave-2 port (tools/port2/world/gen.py; transform port.py 1.1 (d2313233b2)).
 *   function : audio_task_submit   ROM addr : 0x8010FBE0   size: 128 bytes
 *   source   : cloud/work/frontier/w9d/audio_task_submit/best.c (NOT byte-matched; accepted on ROM-vs-C oracle identity)
 * Hand fixes go in game/audio/audio_task_submit.c. */
#include "pp_rt.h"

void pp_audio_task_submit(u32 task);

/* audio_task_submit @ 0x8010FBE0: mechanically ported by port.py */
void pp_audio_task_submit(u32 task)
{
    {
        pp_st_u32(0x80155238u + 0 /*OSScTask_s.next*/, 0);
        pp_st_u32(0x80155288u, 0x80152750u);
        pp_st_u32(0x8015528Cu, 0);
        pp_st_u32(0x80155240u, 2);
        pp_call_i(0x80007C68u, "iii", "memcpy", 3, pp_ai(0x80155248u), pp_ai(task), pp_ai(64u));
        (s32)pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(0x8002E960u), pp_ai(0x80155238u), pp_ai(1));
        (s32)pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(0x8002E928u), pp_ai(670), pp_ai(1));
    }
}

PPRet pp_thunk_audio_task_submit(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_audio_task_submit(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_audio_task_submit = { "audio_task_submit", 0x8010FBE0u, "i", 'v', 32, pp_thunk_audio_task_submit, 'g' };

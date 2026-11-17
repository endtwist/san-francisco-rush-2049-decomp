/*
 * snd_cmd_post_stop_all — queues a type 7 sound command.
 *
 * Waits on the message queue at 0x80142728, allocates a command (snd_cmd_alloc),
 * sets its type byte (+2) to 7, releases the queue and posts the command to the
 * queue at 0x801427A8.
 *
 * ROM: 0x800C878C (104 bytes)
 */
#include "pp_rt.h"

void pp_snd_cmd_post_stop_all(void);

/* snd_cmd_post_stop_all @ 0x800C878C */
void pp_snd_cmd_post_stop_all(void)
{
    {
        u32 sp1C;
        u32 temp_v0;
        (s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(0x80142728u), pp_ai(0), pp_ai(1));
        temp_v0 = pp_call_i(0x80091B00u, "", "snd_cmd_alloc", 0);
        sp1C = temp_v0;
        pp_st_s8(temp_v0 + 2 * 1u, 7);
        (s32)pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(0x80142728u), pp_ai(0), pp_ai(0));
        (s32)pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(0x801427A8u), pp_ai(sp1C), pp_ai(0));
    }
}

PPRet pp_thunk_snd_cmd_post_stop_all(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_snd_cmd_post_stop_all();
    return r;
}
const PPPortInfo pp_info_snd_cmd_post_stop_all = { "snd_cmd_post_stop_all", 0x800C878Cu, "", 'v', 32, pp_thunk_snd_cmd_post_stop_all, 'g' };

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
#include "rom_calls.h"

void pp_snd_cmd_post_stop_all(void);

/* snd_cmd_post_stop_all @ 0x800C878C */
void pp_snd_cmd_post_stop_all(void)
{
    {
        u32 sp1C;
        u32 temp_v0;
        rom_osRecvMesg(0x80142728u, 0, 1);
        temp_v0 = snd_cmd_alloc();
        sp1C = temp_v0;
        pp_st_s8(temp_v0 + 2 * 1u, 7);
        rom_osSendMesg(0x80142728u, 0, 0);
        rom_osSendMesg(0x801427A8u, sp1C, 0);
    }
}

PPRet pp_thunk_snd_cmd_post_stop_all(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_snd_cmd_post_stop_all();
    return r;
}
const PPPortInfo pp_info_snd_cmd_post_stop_all = { "snd_cmd_post_stop_all", 0x800C878Cu, "", 'v', 32, pp_thunk_snd_cmd_post_stop_all, 'g' };

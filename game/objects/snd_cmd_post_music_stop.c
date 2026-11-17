/*
 * snd_cmd_post_music_stop — queues a type 1 sound command.
 *
 * Same as snd_cmd_post_stop_all with type 1: waits on the queue at 0x80142728,
 * allocates a command, sets its type byte (+2) to 1, releases the queue and
 * posts the command to the queue at 0x801427A8.
 *
 * ROM: 0x800C87F4 (104 bytes)
 */
#include "pp_rt.h"
#include "rom_calls.h"

void pp_snd_cmd_post_music_stop(void);

/* snd_cmd_post_music_stop @ 0x800C87F4 */
void pp_snd_cmd_post_music_stop(void)
{
    {
        u32 sp1C;
        u32 temp_v0;
        rom_osRecvMesg(0x80142728u, 0, 1);
        temp_v0 = snd_cmd_alloc();
        sp1C = temp_v0;
        pp_st_s8(temp_v0 + 2 * 1u, 1);
        rom_osSendMesg(0x80142728u, 0, 0);
        rom_osSendMesg(0x801427A8u, sp1C, 0);
    }
}

PPRet pp_thunk_snd_cmd_post_music_stop(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_snd_cmd_post_music_stop();
    return r;
}
const PPPortInfo pp_info_snd_cmd_post_music_stop = { "snd_cmd_post_music_stop", 0x800C87F4u, "", 'v', 32, pp_thunk_snd_cmd_post_music_stop, 'g' };

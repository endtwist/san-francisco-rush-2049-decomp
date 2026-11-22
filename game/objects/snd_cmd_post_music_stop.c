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
#include "native/types.h"
#include "native/nat.h"
#include "rom_calls.h"
SndCmdSlot *pp_snd_cmd_alloc(void);

#define SND_LOCK 0x80142728u /* message queue of the command lock (a host-owned queue) */
#define SND_CMDQ 0x801427A8u /* the sound thread's command queue */

void pp_snd_cmd_post_music_stop(void);

void pp_snd_cmd_post_music_stop(void)
{
    SndCmdSlot *cmd;

    rom_osRecvMesg(SND_LOCK, 0, 1);
    cmd = pp_snd_cmd_alloc();
    /* snd_cmd_alloc returns 0 when all 128 blocks are busy; the original then stores at address 2, which is no member */
    if (cmd != NULL)
        cmd->kind = 1;
    rom_osSendMesg(SND_LOCK, 0, 0);
    rom_osSendMesg(SND_CMDQ, cmd != NULL ? nat_map_n64(cmd) : 0u, 0);
}

PPRet pp_thunk_snd_cmd_post_music_stop(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_snd_cmd_post_music_stop();
    return r;
}
const PPPortInfo pp_info_snd_cmd_post_music_stop = { "snd_cmd_post_music_stop", 0x800C87F4u, "", 'v', 32, pp_thunk_snd_cmd_post_music_stop, 'g' };

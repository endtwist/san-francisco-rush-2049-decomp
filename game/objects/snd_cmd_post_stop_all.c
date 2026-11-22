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
#include "native/types.h"
#include "native/nat.h"
#include "rom_calls.h"
SndCmdSlot *pp_snd_cmd_alloc(void);

#define SND_LOCK 0x80142728u /* message queue of the command lock (a host-owned queue) */
#define SND_CMDQ 0x801427A8u /* the sound thread's command queue */

void pp_snd_cmd_post_stop_all(void);

void pp_snd_cmd_post_stop_all(void)
{
    SndCmdSlot *cmd;

    rom_osRecvMesg(SND_LOCK, 0, 1);
    cmd = pp_snd_cmd_alloc();
    /* snd_cmd_alloc returns 0 when all 128 blocks are busy; the original then stores at address 2, which is no member */
    if (cmd != NULL)
        cmd->kind = 7;
    rom_osSendMesg(SND_LOCK, 0, 0);
    rom_osSendMesg(SND_CMDQ, cmd != NULL ? nat_map_n64(cmd) : 0u, 0);
}

PPRet pp_thunk_snd_cmd_post_stop_all(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_snd_cmd_post_stop_all();
    return r;
}
const PPPortInfo pp_info_snd_cmd_post_stop_all = { "snd_cmd_post_stop_all", 0x800C878Cu, "", 'v', 32, pp_thunk_snd_cmd_post_stop_all, 'g' };

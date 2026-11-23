/*
 * snd_cmd_post_music_stop — queues a type 1 sound command.
 *
 * Same as snd_cmd_post_stop_all with type 1: waits on the queue at 0x80142728,
 * allocates a command, sets its type byte (+2) to 1, releases the queue and
 * posts the command to the queue at 0x801427A8.
 *
 * ROM: 0x800C87F4 (104 bytes)
 */
#include "native/nat_locks.h"
SndCmdSlot *pp_snd_cmd_alloc(void);

void pp_snd_cmd_post_music_stop(void);

void pp_snd_cmd_post_music_stop(void)
{
    SndCmdSlot *cmd;

    nat_lock_take(NAT_LOCK_SOUND);
    cmd = pp_snd_cmd_alloc();
    /* snd_cmd_alloc returns 0 when all 128 blocks are busy; the original then stores at address 2, which is no member */
    if (cmd != NULL)
        cmd->kind = 1;
    nat_lock_give(NAT_LOCK_SOUND);
    nat_snd_cmd_send(cmd);
}

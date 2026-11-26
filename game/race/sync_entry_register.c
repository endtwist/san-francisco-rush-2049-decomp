/*
 * sync_entry_register — queues a sync-entry sound command.
 *
 * Takes the sound lock, allocates a type-0 sound command that holds
 * arg0 and the byte arg1, and posts it to the sound command queue.
 *
 * ROM: 0x800C9194 (124 bytes)
 */
#include "native/nat_locks.h"
SndCmdSlot * pp_snd_cmd_alloc(void);

void pp_sync_entry_register(s32 arg0, s32 arg1);

void pp_sync_entry_register(s32 arg0, s32 arg1)
{
    SndCmdSlot *cmd;

    nat_lock_take(NAT_LOCK_SOUND);
    cmd = pp_snd_cmd_alloc();
    cmd->kind = 0;
    cmd->value = (u32)arg0;
    cmd->arg_word = (cmd->arg_word & 0x00FFFFFFu) | ((u32)(u8)arg1 << 24);    /* a byte store: the high byte of the big-endian word */
    nat_lock_give(NAT_LOCK_SOUND);
    nat_snd_cmd_send(cmd);
}

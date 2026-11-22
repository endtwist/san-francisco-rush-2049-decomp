/*
 * sync_entry_register — queues a sync-entry sound command.
 *
 * Takes the sound lock (0x80142728), allocates a type-0 sound command that holds
 * arg0 and the byte arg1, and posts it to the sound queue at 0x801427A8.
 *
 * ROM: 0x800C9194 (124 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "rom_calls.h"
SndCmdSlot * pp_snd_cmd_alloc(void);

void pp_sync_entry_register(s32 arg0, s32 arg1);

void pp_sync_entry_register(s32 arg0, s32 arg1)
{
    SndCmdSlot *cmd;

    rom_osRecvMesg(0x80142728u, 0, 1);
    cmd = pp_snd_cmd_alloc();
    cmd->kind = 0;
    cmd->value = (u32)arg0;
    cmd->arg08 = (cmd->arg08 & 0x00FFFFFFu) | ((u32)(u8)arg1 << 24);    /* a byte store at +8: the high byte of the big-endian word */
    rom_osSendMesg(0x80142728u, 0, 0);
    rom_osSendMesg(0x801427A8u, nat_map_n64(cmd), 0);
}

PPRet pp_thunk_sync_entry_register(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_sync_entry_register((s32)a[0].v.i, (s32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_sync_entry_register = { "sync_entry_register", 0x800C9194u, "ii", 'v', 32, pp_thunk_sync_entry_register, 'g' };

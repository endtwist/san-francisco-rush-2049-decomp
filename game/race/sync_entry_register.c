/*
 * sync_entry_register — queues a sync-entry sound command.
 *
 * Takes the sound lock (0x80142728), allocates a type-0 sound command that holds
 * arg0 and the byte arg1, and posts it to the sound queue at 0x801427A8.
 *
 * ROM: 0x800C9194 (124 bytes)
 */
#include "pp_rt.h"

void pp_sync_entry_register(s32 arg0, s32 arg1);

void pp_sync_entry_register(s32 arg0, s32 arg1)
{
    {
        u32 sp1C;
        u32 temp_v0;
        (s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(0x80142728u), pp_ai(0), pp_ai(1));
        temp_v0 = pp_call_i(0x80091B00u, "", "snd_cmd_alloc", 0);
        sp1C = temp_v0;
        pp_st_s8(temp_v0 + 2 * 1u, 0);
        pp_st_s32(temp_v0 + 4 * 1u, arg0);
        pp_st_s8(temp_v0 + 8 * 1u, (s8)arg1);
        (s32)pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(0x80142728u), pp_ai(0), pp_ai(0));
        (s32)pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(0x801427A8u), pp_ai(sp1C), pp_ai(0));
    }
}

PPRet pp_thunk_sync_entry_register(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_sync_entry_register((s32)a[0].v.i, (s32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_sync_entry_register = { "sync_entry_register", 0x800C9194u, "ii", 'v', 32, pp_thunk_sync_entry_register, 'g' };

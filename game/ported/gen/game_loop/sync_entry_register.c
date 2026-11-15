/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : sync_entry_register
 *   ROM addr : 0x800C9194   size: 124 bytes   image: game (0x80086A50)
 *   subsystem: game_loop
 *   source   : SFRush2049-decomp/src/blob/sync_entry_register.c (byte-matched; lock src/blob/sync_entry_register.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/sync_entry_register.c (see docs/058). */
#include "pp_rt.h"

void pp_sync_entry_register(s32 arg0, s32 arg1);

/* sync_entry_register @ 0x800C9194: mechanically ported by port.py */
void pp_sync_entry_register(s32 arg0, s32 arg1)
{
    {
        u32 sp1C;
        u32 temp_v0;
        ((s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai((u32)(((u32)(0x80142728u)))), pp_ai((u32)(((u32)((((u32)(0))))))), pp_ai((u32)(1))));
        (temp_v0 = (u32)(pp_call_i(0x80091B00u, "", "func_80091B00", 0)));
        (sp1C = (u32)(temp_v0));
        pp_st_s8(((u32)((((u32)(((u32)(temp_v0))) + (u32)((2)) * 1u)))), ((s8)(0)));
        pp_st_s32(((u32)((((u32)(((u32)(temp_v0))) + (u32)((4)) * 1u)))), arg0);
        pp_st_s8(((u32)((((u32)(((u32)(temp_v0))) + (u32)((8)) * 1u)))), ((s8)(arg1)));
        ((s32)pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai((u32)(((u32)(0x80142728u)))), pp_ai((u32)((((u32)(0))))), pp_ai((u32)(0))));
        ((s32)pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai((u32)(((u32)(0x801427A8u)))), pp_ai((u32)(((u32)(sp1C)))), pp_ai((u32)(0))));
    }
}

PPRet pp_thunk_sync_entry_register(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_sync_entry_register((s32)a[0].v.i, (s32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_sync_entry_register = { "sync_entry_register", 0x800C9194u, "ii", 'v', 32, pp_thunk_sync_entry_register, 'g' };

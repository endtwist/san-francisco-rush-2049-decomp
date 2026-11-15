/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : sync_acquire_menu
 *   ROM addr : 0x8010FBB4   size: 44 bytes   image: game (0x80086A50)
 *   subsystem: frontend
 *   source   : SFRush2049-decomp/src/blob/sync_acquire_menu.c (byte-matched; lock src/blob/sync_acquire_menu.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/sync_acquire_menu.c (see docs/058). */
#include "pp_rt.h"

void pp_sync_acquire_menu(void);

/* sync_acquire_menu @ 0x8010FBB4: mechanically ported by port.py */
void pp_sync_acquire_menu(void)
{
    {
        ((s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai((u32)(((u32)(0x80152750u)))), pp_ai((u32)(((u32)((((u32)(0))))))), pp_ai((u32)(1))));
    }
}

PPRet pp_thunk_sync_acquire_menu(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_sync_acquire_menu();
    return r;
}
const PPPortInfo pp_info_sync_acquire_menu = { "sync_acquire_menu", 0x8010FBB4u, "", 'v', 32, pp_thunk_sync_acquire_menu, 'g' };

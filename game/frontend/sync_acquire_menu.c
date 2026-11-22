/*
 * sync_acquire_menu — takes the message-queue lock at 0x80152750.
 *
 * Calls osRecvMesg on the queue, blocking, and returns without releasing it.
 *
 * ROM: 0x8010FBB4 (44 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "rom_calls.h"

void pp_sync_acquire_menu(void);

void pp_sync_acquire_menu(void)
{
    {
        rom_osRecvMesg(nat_map_n64(&unk_80152750), 0, 1);      /* the menu lock: a queue object of the kernel */
    }
}

PPRet pp_thunk_sync_acquire_menu(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_sync_acquire_menu();
    return r;
}
const PPPortInfo pp_info_sync_acquire_menu = { "sync_acquire_menu", 0x8010FBB4u, "", 'v', 32, pp_thunk_sync_acquire_menu, 'g' };

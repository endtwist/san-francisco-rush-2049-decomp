/*
 * sync_acquire_menu — takes the message-queue lock at 0x80152750.
 *
 * Calls osRecvMesg on the queue, blocking, and returns without releasing it.
 *
 * ROM: 0x8010FBB4 (44 bytes)
 */
#include "pp_rt.h"

void pp_sync_acquire_menu(void);

void pp_sync_acquire_menu(void)
{
    {
        (s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(0x80152750u), pp_ai(0), pp_ai(1));
    }
}

PPRet pp_thunk_sync_acquire_menu(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_sync_acquire_menu();
    return r;
}
const PPPortInfo pp_info_sync_acquire_menu = { "sync_acquire_menu", 0x8010FBB4u, "", 'v', 32, pp_thunk_sync_acquire_menu, 'g' };

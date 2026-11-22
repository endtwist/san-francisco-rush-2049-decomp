/*
 * rumble_init_all — initialises the rumble motors of all four controller paks.
 *
 * Clears 0x8011EAE4, takes the pak lock, then for each of the four pak records (0x80144030, 772 bytes each) that has a
 * pak present: clears its motor-on flag, calls osMotorInit and, when the motor accepts the stop command, clears
 * its motor-stopped flag. Releases the lock. Also holds the pak-queue helpers: the message queue at 0x801497D0 is
 * created on first use and works as the lock.
 *
 * ROM: 0x800A13E8 (276 bytes)
 *
 * Native: the port records are paks[4] (PakState); the byte at +124 is the model's motorOn and the one at +125 its request level
 * (the original's names for the two are the other way round). The queue, the lock message slot and the pak file system record
 * (the record's bytes from +12) are libultra objects: platform state outside the model, so the OS calls keep their ROM
 * addresses; the message the lock hands back is not read: it goes to a message slot of the file, which the thunk gives the stack
 * address the original's frame had while the callee is still a ROM-address call.
 */
#include "pp_rt.h"
#include "native/nat_idx.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_locks.h"
#include "native/nat_thunk_buf.h"
#include "rom_calls.h"

#undef rumble_init_all   /* rom_calls.h names every ROM function as a call macro; this file defines it */

static void rumble_pak_lock(void);
void pp_rumble_init_all(void);

static void rumble_pak_lock(void)
{
    nat_pak_lock_take(0);   /* makes the Controller Pak lock on its first use */
}

/* rumble_init_all @ 0x800A13E8: motors of the ports that have a Rumble Pak are initialised (the stop command clears the motor-on flag) */
void pp_rumble_init_all(void)
{
    s32 i;

    rumble.enabled = 0;
    rumble_pak_lock();
    for (i = 0; i < 4; i++) {
        PakState *pak = &paks[NAT_IDX(i, 4)];
        u32 pfs = nat_map_n64(pak) + 12u;

        if (!pak->rumble_pak)
            continue;
        pak->request = 0;
        osMotorInit(0x80035458u, pfs, i);
        if (__osMotorAccess(pfs, 0) == 0)
            pak->motorOn = 0;
    }
    nat_pak_lock_release();
}

PPRet pp_thunk_rumble_init_all(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_rumble_init_all();
    return r;
}
const PPPortInfo pp_info_rumble_init_all = { "rumble_init_all", 0x800A13E8u, "", 'v', 32, pp_thunk_rumble_init_all, 'g' };

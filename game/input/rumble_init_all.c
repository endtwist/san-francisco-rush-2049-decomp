/*
 * rumble_init_all — initialises the rumble motors of all four controller paks.
 *
 * Clears rumble.enabled, takes the pak lock, then for each of the four pak records that has a Rumble Pak: clears its request level,
 * calls osMotorInit and, when the motor accepts the stop command, clears its motor-on flag. Releases the lock. The pak lock is
 * created on first use.
 *
 * ROM: 0x800A13E8 (276 bytes)
 */
#include "native/array_idx.h"
#include "native/mutexes.h"
#include "save/pak_pfs.h"


void pp_rumble_init_all(void);

static void rumble_pak_lock(void)
{
    pak_mutex_take(0);   /* makes the Controller Pak lock on its first use */
}

void pp_rumble_init_all(void)
{
    s32 i;

    rumble.enabled = 0;
    rumble_pak_lock();
    for (i = 0; i < 4; i++) {
        PakState *pak = &paks[ARRAY_IDX(i, 4)];
        OSPfs pfs;

        if (!pak->rumble_pak)
            continue;
        pak->request = 0;
        pak_pfs_load(&pfs, pak);
        osMotorInit(service_queue(SERVICE_QUEUE_SI_EVENT), &pfs, i);
        if (__osMotorAccess(&pfs, 0) == 0)
            pak->motorOn = 0;
        pak_pfs_store(pak, &pfs);
    }
    pak_mutex_release();
}

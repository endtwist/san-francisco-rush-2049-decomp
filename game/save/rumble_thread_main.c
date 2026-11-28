/*
 * rumble_thread_main — Rumble Pak motor thread.
 *
 * Creates its message queue (SERVICE_QUEUE_RUMBLE) and registers it as a scheduler client; then, once per scheduler message and under the
 * pak lock, it visits the four ports that have a Rumble Pak. Per port a phase counter cycles 0..9, and the requested level (limited
 * to 40) becomes the current level, falling by at most one per step. Rumble disabled or level 0 switches the motor off; level 10
 * and above switches it on; levels 1..9 use the bit pattern rumble_patterns[level] indexed by the phase. Motor commands go through
 * __osMotorAccess, with one osMotorInit retry on failure. When no thread can send a scheduler message, osRecvMesg answers -1 and
 * the thread returns instead of running another pass.
 *
 * ROM: 0x8008A77C (676 bytes)  rumble_thread_main
 * ROM: 0x8008A6FC  pak_lock_init
 * ROM: 0x8008A704  pak_lock
 * ROM: 0x8008A774  pak_lock_release
 */
#include "native/array_idx.h"
#include "native/mutexes.h"
#include "save/pak_pfs.h"


static void rumble_pak_queue_init(void);
static void rumble_pak_lock(void);
static void rumble_pak_unlock(void);
static s32 motor_access(s32 port, s32 on);
static s32 motor_init(s32 port);
static void motor_set(s32 port, s32 on);
void rumble_thread_main(void *arg);

static OSScClient client;      /* the thread's scheduler client */
static OSMesg tick_message;

static void rumble_pak_queue_init(void)
{
    siq_created = 1;
    mutex_create(MUTEX_PAK);
}

static void rumble_pak_lock(void)
{
    if (!siq_created) {
        rumble_pak_queue_init();
    }
    mutex_take(MUTEX_PAK);
}

static void rumble_pak_unlock(void)
{
    mutex_give(MUTEX_PAK);
}

/* The motor calls work on the OSPfs of the port record (paks[port] from byte 12 on, pak_pfs.h): the original passes the record's own
 * OSPfs, so what osMotorInit writes there (status, queue, channel, active bank) stays in the record. */
static s32 motor_access(s32 port, s32 on)
{
    PakState *pak = &paks[ARRAY_IDX(port, 4)];
    OSPfs pfs;
    s32 result;

    pak_pfs_load(&pfs, pak);
    result = __osMotorAccess(&pfs, on);
    pak_pfs_store(pak, &pfs);
    return result;
}

static s32 motor_init(s32 port)
{
    PakState *pak = &paks[ARRAY_IDX(port, 4)];
    OSPfs pfs;
    s32 result;

    pak_pfs_load(&pfs, pak);
    result = osMotorInit(service_queue(SERVICE_QUEUE_SI_EVENT), &pfs, port);
    pak_pfs_store(pak, &pfs);
    return result;
}

/* switches the motor of a port on or off through __osMotorAccess; after a failure the motor is initialised once and the access
 * tried again. The flag of the port record follows the motor only when the access worked. */
static void motor_set(s32 port, s32 on)
{
    s32 retried = 0;
    while (1) {
        if (motor_access(port, on) == 0) {
            paks[port].motorOn = (s8)on;
            break;
        }
        if (retried) {
            break;
        }
        if (motor_init(port) != 0) {
            break;
        }
        retried = 1;
    }
}

void rumble_thread_main(void *arg)
{
    s32 port;
    (void)arg;
    service_queue_create(SERVICE_QUEUE_RUMBLE);
    sched_add_client(&client, service_queue(SERVICE_QUEUE_RUMBLE));
    for (;;) {
        if (osRecvMesg(service_queue(SERVICE_QUEUE_RUMBLE), &tick_message, OS_MESG_BLOCK) != 0) {
            return;
        }
        rumble_pak_lock();
        for (port = 0; port < 4; port++) {
            PakState *pak = &paks[ARRAY_IDX(port, 4)];
            s32 level;
            s32 on;
            if (!pak->rumble_pak) {
                continue;
            }
            pak->phase = (s16)(pak->phase + 1);
            if (pak->phase >= 10) {
                pak->phase = 0;
            }
            level = pak->request;
            if (level > 40) {
                level = 40;
            }
            if (level < pak->level) {
                level = pak->level - 1;
            }
            pak->level = (s8)level;
            if (rumble.enabled == 0 || level <= 0) {
                on = 0;
            } else if (level >= 10) {
                on = 1;
            } else {
                on = (rumble_patterns[ARRAY_IDX(level, 10)] & (1 << (pak->phase & 31))) != 0;
            }
            if (on) {
                if (!pak->motorOn) {
                    motor_set(port, 1);
                }
            } else if (pak->motorOn) {
                if (!rumble.enabled) {
                    motor_init(port);
                }
                motor_set(port, 0);
            }
        }
        rumble_pak_unlock();
    }
}

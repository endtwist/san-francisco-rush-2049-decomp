/*
 * rumble_thread_main — Rumble Pak motor thread.
 *
 * Creates its message queue (NAT_Q_RUMBLE) and registers it as a scheduler
 * client; then, once per scheduler message and under the pak lock, it
 * visits the four ports that have a Rumble Pak (record +6). Per port a
 * phase counter (+0x80) cycles 0..9, and the requested level (+125,
 * limited to 40) becomes the current level (+126), falling by at most one
 * per step. Rumble disabled (0x8011EAE4) or level 0 switches the motor
 * off; level 10 and above switches it on; levels 1..9 use the bit
 * pattern rumble_patterns[level] indexed by the phase. Motor commands go
 * through __osMotorAccess, with one osMotorInit retry on failure.
 *
 * File-local helpers: pak_lock_init, pak_lock and pak_lock_release (the
 * lock described in pak_lock.c; here rumble_pak_queue_init, rumble_pak_lock and rumble_pak_unlock, because rom_calls.h
 * owns the ROM names).
 *
 * ROM: 0x8008A77C (676 bytes)  rumble_thread_main
 * ROM: 0x8008A6FC  pak_lock_init
 * ROM: 0x8008A704  pak_lock
 * ROM: 0x8008A774  pak_lock_release
 *
 * Native: the message queue, the scheduler client and the pak file system records are platform objects (nat_queues.h: the queue handle, OSScClient, the OSPfs
 * of a port from nat_pfs), outside the model; the OS calls are the typed platform calls. The messages the lock and the scheduler hand back are not used:
 * they go to a message pointer of the thread, and the scheduler client record that the original keeps in the thread's frame is a static of the file (it
 * lives as long as the thread, which never returns).
 * The wait on the client queue is the platform's: when no thread can send, osRecvMesg answers -1 and the thread returns instead of running a pass of the motor loop.
 * Never called in the 22 sessions and a thread that never returns: its cases are the thread's work for a sequence of scheduler messages
 * (tools/native/targeted/r5_u6_rumble_thread_main.py); a case ends at the first blocking osRecvMesg its call log has no answer for.
 * dc-park: yes
 */
#include "pp_rt.h"
#include "native/nat_idx.h"
#include "native/types.h"
#include "native/nat_locks.h"
#include "native/nat_queues.h"
#include "native/nat.h"

#undef rumble_thread_main   /* rom_calls.h names every ROM function as a call macro; this file defines it */

static void rumble_pak_queue_init(void);
static void rumble_pak_lock(void);
static void rumble_pak_unlock(void);
static OSPfs *pfs_of(s32 port);
static void motor_set(s32 port, s32 on);
void rumble_thread_main(void *arg);

static OSScClient client;      /* the thread's scheduler client record */
static OSMesg tick_message;

static void rumble_pak_queue_init(void)
{
    siq_created = 1;
    nat_lock_create(NAT_LOCK_PAK);
}

static void rumble_pak_lock(void)
{
    if (!siq_created) {
        rumble_pak_queue_init();
    }
    nat_lock_take(NAT_LOCK_PAK);
}

static void rumble_pak_unlock(void)
{
    nat_lock_give(NAT_LOCK_PAK);
}

/* the pak file system record of a port (an OSPfs, platform state) */
static OSPfs *pfs_of(s32 port)
{
    return nat_pfs(port);
}

/* switches the motor of a port on or off through __osMotorAccess; after a failure the motor is initialised once and the access
 * tried again. The flag of the port record follows the motor only when the access worked. */
static void motor_set(s32 port, s32 on)
{
    s32 retried = 0;
    while (1) {
        if (__osMotorAccess(pfs_of(port), on) == 0) {
            paks[port].motorOn = (s8)on;
            break;
        }
        if (retried) {
            break;
        }
        if (osMotorInit(nat_queue(NAT_Q_SI_EVENT), pfs_of(port), port) != 0) {
            break;
        }
        retried = 1;
    }
}

/* rumble_thread_main @ 0x8008A77C */
void rumble_thread_main(void *arg)
{
    s32 port;
    (void)arg;
    nat_queue_create(NAT_Q_RUMBLE);
    nat_sched_add_client(&client, nat_queue(NAT_Q_RUMBLE));
    for (;;) {
        if (osRecvMesg(nat_queue(NAT_Q_RUMBLE), &tick_message, OS_MESG_BLOCK) != 0) {
            return;   /* the wait on the client queue ended without a scheduler message (no thread is left that could send one): the thread has no work */
        }
        rumble_pak_lock();
        for (port = 0; port < 4; port++) {
            PakState *pak = &paks[NAT_IDX(port, 4)];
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
                on = (rumble_patterns[NAT_IDX(level, 10)] & (1 << (pak->phase & 31))) != 0;
            }
            if (on) {
                if (!pak->motorOn) {
                    motor_set(port, 1);
                }
            } else if (pak->motorOn) {
                if (!rumble.enabled) {
                    osMotorInit(nat_queue(NAT_Q_SI_EVENT), pfs_of(port), port);
                }
                motor_set(port, 0);
            }
        }
        rumble_pak_unlock();
    }
}

PPRet pp_thunk_rumble_thread_main(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    rumble_thread_main(NULL);
    return r;
}
const PPPortInfo pp_info_rumble_thread_main = { "rumble_thread_main", 0x8008A77Cu, "i", 'v', 32, pp_thunk_rumble_thread_main, 'g' };

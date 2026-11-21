/*
 * rumble_thread_main — Rumble Pak motor thread.
 *
 * Creates the message queue at 0x80154378 and registers it as a scheduler
 * client; then, once per scheduler message and under the pak lock, it
 * visits the four ports that have a Rumble Pak (record +6). Per port a
 * phase counter (+0x80) cycles 0..9, and the requested level (+125,
 * limited to 40) becomes the current level (+126), falling by at most one
 * per step. Rumble disabled (0x8011EAE4) or level 0 switches the motor
 * off; level 10 and above switches it on; levels 1..9 use the bit
 * pattern at 0x8011ECEC[level] indexed by the phase. Motor commands go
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
 * Native: the message queues, the scheduler and the pak file system records are libultra objects (platform state outside the
 * model), so the OS calls keep their ROM addresses and the converted callees take the objects themselves at the switch. The
 * messages the lock and the scheduler hand back are not used: they go to message slots of the file, and the scheduler client
 * record that the original keeps in the thread's frame is a static of the file too (it lives as long as the thread, which never
 * returns); the thunk gives them stack addresses while the callees are still ROM-address calls. The record of a port's pak
 * file system is the 772-byte port record's bytes from +12.
 * Never called in the 22 sessions and a thread that never returns: its cases are the thread's work for a sequence of scheduler messages
 * (tools/native/targeted/r5_u6_rumble_thread_main.py); a case ends at the first blocking osRecvMesg its call log has no answer for.
 * dc-park: yes
 */
#include "pp_rt.h"
#include "native/nat_idx.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_thunk_buf.h"
#include "native/nat_buf.h"
#include "rom_calls.h"

#undef rumble_thread_main   /* rom_calls.h names every ROM function as a call macro; this file defines it */

static void rumble_pak_queue_init(void);
static void rumble_pak_lock(void);
static void rumble_pak_unlock(void);
static u32 pfs_of(s32 port);
static void motor_set(s32 port, s32 on);
void rumble_thread_main(void *arg);

typedef struct SchedClient {    /* OSScClient: the scheduler's list link and the client's queue */
    u32 next;
    u32 queue;
} SchedClient;

static SchedClient client;      /* the thread's scheduler client record */
static u32 lock_message;        /* message slots of the lock and of the scheduler queue, written by osRecvMesg and not read */
static u32 tick_message;

static void rumble_pak_queue_init(void)
{
    siq_created = 1;
    rom_osCreateMesgQueue(0x801497D0u, 0x801527E4u, 1);
    rom_osSendMesg(0x801497D0u, 0, 0);
}

static void rumble_pak_lock(void)
{
    if (!siq_created) {
        rumble_pak_queue_init();
    }
    rom_osRecvMesg(0x801497D0u, nat_map_n64(&lock_message), 1);
}

static void rumble_pak_unlock(void)
{
    rom_osSendMesg(0x801497D0u, 0, 0);
}

/* the pak file system record of a port (an OSPfs, platform state) starts 12 bytes into the port record */
static u32 pfs_of(s32 port)
{
    return nat_map_n64(&paks[NAT_IDX(port, 4)]) + 12u;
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
        if (osMotorInit(0x80035458u, pfs_of(port), port) != 0) {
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
    rom_osCreateMesgQueue(0x80154378u, 0x8015439Cu, 1);
    osScAddClient(0x8002E8E8u, nat_map_n64(&client), 0x80154378u);
    for (;;) {
        rom_osRecvMesg(0x80154378u, nat_map_n64(&tick_message), 1);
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
                on = (arr_8011ECEC[NAT_IDX(level, 10)] & (1 << (pak->phase & 31))) != 0;
            }
            if (on) {
                if (!pak->motorOn) {
                    motor_set(port, 1);
                }
            } else if (pak->motorOn) {
                if (!rumble.enabled) {
                    osMotorInit(0x80035458u, pfs_of(port), port);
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
    /* the three records live as long as the thread (the scheduler keeps the client's address): each gets its own pseudo address, none a word of some thread's stack */
    (void)nat_local_addr(&client, sizeof client);
    (void)nat_local_addr(&lock_message, sizeof lock_message);
    (void)nat_local_addr(&tick_message, sizeof tick_message);
    rumble_thread_main(NULL);
    return r;
}
const PPPortInfo pp_info_rumble_thread_main = { "rumble_thread_main", 0x8008A77Cu, "i", 'v', 32, pp_thunk_rumble_thread_main, 'g' };

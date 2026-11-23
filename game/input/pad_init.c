/*
 * pad_init — starts the controller interface.
 *
 * Creates the controller message queue (NAT_Q_SI_EVENT), registers it for the SI event, takes the pak lock, calls osContInit (status in
 * cont_status, bitpattern in bitpattern), releases the lock and clears the rumble flag of the four pad records
 * (pads, 16 bytes each). Holds the pak lock helpers shared with rumble_init_all; the lock is the host queue NAT_LOCK_PAK.
 *
 * ROM: 0x800E7710 (248 bytes)
 *
 * Native: the message queue is a platform handle (nat_queues.h), the message buffer and the controller status are platform objects too: the status
 * array and the bit pattern are statics of the file, osContInit is the typed platform call. The message the lock hands back is not used.
 * si_message (the s16 payload of the SI event) has its two bytes in the model as unlock_frames[4].frame[0..1], where the model puts them; the event
 * message is the address of that object.
 * Never called in the 22 sessions (it runs before them): there are no recorded cases for it.
 */
#include "pp_rt.h"
#include "native/nat_idx.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_locks.h"
#include "native/nat_queues.h"
#include "rom_calls.h"
#include "input/input.h"

#undef pad_init   /* rom_calls.h names every ROM function as a call macro; this file defines it */

static void pad_pak_lock(void);
static void pad_pak_unlock(void);
void pad_init(void);

static void pad_pak_lock(void)
{
    nat_pak_lock_take(0);   /* makes the Controller Pak lock on its first use */
}

static void pad_pak_unlock(void)
{
    nat_pak_lock_release();
}

/* pad_init @ 0x800E7710 */
void pad_init(void)
{
    static OSContStatus status[MAXCONTROLLERS];   /* the status records osContInit fills (platform objects) */
    static s16 si_message = 5;                    /* the message of the SI event: a query finished (the pad read compares the s16 it points at) */
    s32 i;
    nat_queue_create(NAT_Q_SI_EVENT);
    unlock_frames[4].frame[0] = 0;   /* si_message = 5 (big-endian s16) */
    unlock_frames[4].frame[1] = 5;
    osSetEventMesg(OS_EVENT_SI, nat_queue(NAT_Q_SI_EVENT), &si_message);
    pad_pak_lock();
    osContInit(nat_queue(NAT_Q_SI_EVENT), &bitpattern, status);
    for (i = 0; i < MAXCONTROLLERS; i++) {   /* the model keeps the two bytes of each status record the game reads (pak_insert_poll) */
        cont_status[i].status = status[i].status;
        cont_status[i].errnum = status[i].errnum;
    }
    pad_pak_unlock();
    for (i = 0; i < 4; i++) {
        pads[NAT_IDX(i, 4)].connected = 0;
    }
}

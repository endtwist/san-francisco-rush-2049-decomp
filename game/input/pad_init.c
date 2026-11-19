/*
 * pad_init — starts the controller interface.
 *
 * Creates the message queue 0x80035458, registers it for the SI event, takes the pak lock, calls osContInit (status at
 * 0x80149440, bitpattern at 0x80111950), releases the lock and clears the rumble flag of the four pad records
 * (0x80156CF0, 16 bytes each). Holds the pak lock helpers shared with rumble_init_all; the lock is the message queue
 * 0x801497D0.
 *
 * ROM: 0x800E7710 (248 bytes)
 *
 * Native: the message queues, the message buffers and the controller status are libultra objects: platform state outside the
 * model, so the OS calls keep their ROM addresses (the converted callees take the objects themselves at the switch). The
 * message the lock hands back is not used: it goes to a message slot of the file (lock_message, which the thunk gives a stack
 * address while the callee is still a ROM-address call; the converted callee takes &lock_message). si_message (the s16 payload of the SI event, a static of
 * this function at 0x80150F58) has its two bytes in the model as unlock_frames[4].frame[0..1], where the model puts them.
 * Never called in the 22 sessions (it runs before them): there are no recorded cases for it.
 */
#include "pp_rt.h"
#include "native/nat_idx.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_thunk_buf.h"
#include "rom_calls.h"

#undef pad_init   /* rom_calls.h names every ROM function as a call macro; this file defines it */

static void pad_pak_queue_init(void);
static void pad_pak_lock(void);
static void pad_pak_unlock(void);
void pad_init(void);

static u32 lock_message;   /* the message slot of the lock, written by osRecvMesg and not read */

static void pad_pak_queue_init(void)
{
    if (!siq_created) {
        siq_created = 1;
        rom_osCreateMesgQueue(0x801497D0u, 0x801527E4u, 1);
        rom_osSendMesg(0x801497D0u, 0, 0);
    }
}

static void pad_pak_lock(void)
{
    pad_pak_queue_init();
    rom_osRecvMesg(0x801497D0u, nat_map_n64(&lock_message), 1);
}

static void pad_pak_unlock(void)
{
    rom_osSendMesg(0x801497D0u, 0, 0);
}

/* pad_init @ 0x800E7710 */
void pad_init(void)
{
    s32 i;
    rom_osCreateMesgQueue(0x80035458u, 0x80150F18u, 8);
    unlock_frames[4].frame[0] = 0;   /* si_message = 5 (big-endian s16) */
    unlock_frames[4].frame[1] = 5;
    rom_osSetEventMesg(5, 0x80035458u, 0x80150F58u);
    pad_pak_lock();
    osContInit(0x80035458u, 0x80111950u, 0x80149440u);
    pad_pak_unlock();
    for (i = 0; i < 4; i++) {
        pads[NAT_IDX(i, 4)].connected = 0;
    }
}

PPRet pp_thunk_pad_init(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    nat_alias_add(&lock_message, 1, 0x8081A5F0u);
    pad_init();
    nat_alias_end();
    return r;
}
const PPPortInfo pp_info_pad_init = { "pad_init", 0x800E7710u, "", 'v', 32, pp_thunk_pad_init, 'g' };

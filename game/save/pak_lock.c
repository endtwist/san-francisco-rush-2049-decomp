/*
 * pak_lock — takes the Controller Pak lock.
 *
 * The lock is the one-slot message queue at 0x801497D0. On first use
 * (flag 0x8011194C clear) pak_lock_init creates the queue with its
 * buffer at 0x801527E4 and posts one message; pak_lock then blocks in
 * osRecvMesg until it receives that message. Release is an osSendMesg
 * to the same queue.
 *
 * ROM: 0x8008A704 (112 bytes)  pak_lock
 * ROM: 0x8008A6FC  pak_lock_init
 * Native: the flag is siq_created. The queue and its buffer are platform objects outside the state model (OSMesgQueue, nat_platform.h): the
 * osCreateMesgQueue / osSendMesg / osRecvMesg callees still take their N64 addresses until the platform layer replaces them. The message slot
 * of the receive is a local word given a stack address for the call (nat_local_addr).
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat_buf.h"
#include "rom_calls.h"

static void pp_pak_lock_init(void);
void pp_pak_lock(void);

static
void pp_pak_lock_init(void)
{
    siq_created = 1;
    rom_osCreateMesgQueue(0x801497D0u, 0x801527E4u, 1);
    rom_osSendMesg(0x801497D0u, 0, 0);
}

void pp_pak_lock(void)
{
    u32 message = 0;
    u32 message_addr;

    if (!siq_created) {
        pp_pak_lock_init();
    }
    message_addr = nat_local_addr(&message, sizeof message);
    rom_osRecvMesg(0x801497D0u, message_addr, 1);
    nat_local_release(&message);
}

PPRet pp_thunk_pak_lock(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_pak_lock();
    return r;
}
const PPPortInfo pp_info_pak_lock = { "pak_lock", 0x8008A704u, "", 'v', 32, pp_thunk_pak_lock, 'g' };

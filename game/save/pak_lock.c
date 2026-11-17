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
 */
#include "pp_rt.h"

static void pp_pak_lock_init(void);
void pp_pak_lock(void);

static
void pp_pak_lock_init(void)
{
    {
        pp_st_s8(0x8011194Cu, 1);
        pp_call_v(0x80006A00u, "iii", "osCreateMesgQueue", 3, pp_ai(0x801497D0u), pp_ai(0x801527E4u), pp_ai(1));
        (s32)pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(0x801497D0u), pp_ai(0), pp_ai(0));
    }
}

void pp_pak_lock(void)
{
    PP_FRAME(_fp, 8);
    {
        if (!pp_ld_s8(0x8011194Cu))
            {
                pp_pak_lock_init();
            }
        (s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(0x801497D0u), pp_ai(_fp + 0), pp_ai(1));
    }
}

PPRet pp_thunk_pak_lock(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_pak_lock();
    return r;
}
const PPPortInfo pp_info_pak_lock = { "pak_lock", 0x8008A704u, "", 'v', 32, pp_thunk_pak_lock, 'g' };

/*
 * nat_locks.h -- the two OS mutexes the frontend and the text code take, and the sound command queue, as functions.
 *
 * The font mutex (0x801461D0) is a one-message OS queue every text user takes around a font change: nat_font_lock_take / nat_font_lock_release, and
 * nat_font_set_locked for the take / text_font_set / release sequence all of them share. The sound command lock (0x80142728) guards the pool the
 * sound commands are allocated from; the filled command is posted to the sound thread's queue (0x801427A8) with nat_snd_cmd_send.
 * The Controller Pak lock (0x801497D0, created on first use: siq_created) is taken with nat_pak_lock_take, whose operand is the address of the word the
 * message is received into, and released with nat_pak_lock_release.
 * The queues are objects of the emulated kernel until the platform layer (nat_platform.h) holds them: the calls below are the only code that names
 * their addresses, so that switch is one change here. The locks by id (nat_lock_ids.h) are included here.
 */
#ifndef NAT_LOCKS_H
#define NAT_LOCKS_H
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"

#define NAT_FONT_LOCK 0x801461D0u       /* the font mutex queue */
#define NAT_SND_LOCK 0x80142728u        /* the sound command lock queue */
#define NAT_SND_QUEUE 0x801427A8u       /* the sound thread's command queue */
#define NAT_PAK_LOCK 0x801497D0u        /* the Controller Pak lock queue */
#define NAT_PAK_LOCK_BUF 0x801527E4u    /* its one-message buffer */

s32 pp_text_font_set(s32 selection);    /* frontend/text_font_set.c */

static inline void nat_font_lock_take(void)
{
    (void)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(NAT_FONT_LOCK), pp_ai(0), pp_ai(1));
}

static inline void nat_font_lock_release(void)
{
    (void)pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(NAT_FONT_LOCK), pp_ai(0), pp_ai(0));
}

/* selects font `font` under the font mutex; returns the previous font */
static inline s32 nat_font_set_locked(s32 font)
{
    s32 previous;

    nat_font_lock_take();
    previous = pp_text_font_set(font);
    nat_font_lock_release();
    return previous;
}

static inline void nat_snd_lock_take(void)
{
    (void)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(NAT_SND_LOCK), pp_ai(0), pp_ai(1));
}

static inline void nat_snd_lock_release(void)
{
    (void)pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(NAT_SND_LOCK), pp_ai(0), pp_ai(0));
}

/* posts a filled sound command to the sound thread */
static inline void nat_snd_cmd_send(const SndCmdSlot *cmd)
{
    (void)pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(NAT_SND_QUEUE), pp_ai(nat_map_n64(cmd)), pp_ai(0));
}

/* takes the Controller Pak lock (the queue is made and primed on first use); `message_addr` is where the received message is stored */
static inline void nat_pak_lock_take(u32 message_addr)
{
    if (siq_created == 0) {
        siq_created = 1;
        pp_call_v(0x80006A00u, "iii", "osCreateMesgQueue", 3, pp_ai(NAT_PAK_LOCK), pp_ai(NAT_PAK_LOCK_BUF), pp_ai(1));
        (void)pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(NAT_PAK_LOCK), pp_ai(0), pp_ai(0));
    }
    (void)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(NAT_PAK_LOCK), pp_ai(message_addr), pp_ai(1));
}

static inline void nat_pak_lock_release(void)
{
    (void)pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(NAT_PAK_LOCK), pp_ai(0), pp_ai(0));
}

#include "native/nat_lock_ids.h"   /* NatLockId, nat_lock_create / nat_lock_take / nat_lock_give */

#endif

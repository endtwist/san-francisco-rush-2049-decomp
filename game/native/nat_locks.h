/*
 * nat_locks.h -- the two OS mutexes the frontend and the text code take, and the sound command queue, as functions.
 *
 * The font mutex (0x801461D0) is a one-message OS queue every text user takes around a font change: nat_font_lock_take / nat_font_lock_release, and
 * nat_font_set_locked for the take / text_font_set / release sequence all of them share. The sound command lock (0x80142728) guards the pool the
 * sound commands are allocated from; the filled command is posted to the sound thread's queue (0x801427A8) with nat_snd_cmd_send.
 * The Controller Pak lock (0x801497D0, created on first use: siq_created) is taken with nat_pak_lock_take, whose operand is the address of the word the
 * message is received into, and released with nat_pak_lock_release.
 * The font mutex, the sound command lock and the Controller Pak lock are the host queues of nat_host.c (nat_text_lock, nat_snd_lock, nat_si_queue),
 * one object each for every caller; only the sound thread's command queue (0x801427A8) is still a queue of the emulated kernel. The locks by id (nat_lock_ids.h) are included here.
 */
#ifndef NAT_LOCKS_H
#define NAT_LOCKS_H
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_lock_ids.h"

#define NAT_SND_QUEUE 0x801427A8u       /* the sound thread's command queue */

s32 pp_text_font_set(s32 selection);    /* frontend/text_font_set.c */

static inline void nat_font_lock_take(void) { nat_lock_take(NAT_LOCK_FONT); }       /* the font mutex is the text display lock of nat_host.h */

static inline void nat_font_lock_release(void) { nat_lock_give(NAT_LOCK_FONT); }

/* selects font `font` under the font mutex; returns the previous font */
static inline s32 nat_font_set_locked(s32 font)
{
    s32 previous;

    nat_font_lock_take();
    previous = pp_text_font_set(font);
    nat_font_lock_release();
    return previous;
}

/* the sound command lock */
#ifndef NAT_HOST_H     /* the same function as nat_host.h's: whichever header comes first defines it */
static inline void nat_snd_lock_take(void) { nat_lock_take(NAT_LOCK_SOUND); }
#endif
static inline void nat_snd_lock_release(void) { nat_lock_give(NAT_LOCK_SOUND); }

/* posts a filled sound command to the sound thread (NULL, the command pool being exhausted, posts the message word 0) */
static inline void nat_snd_cmd_send(const SndCmdSlot *cmd)
{
    (void)pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(NAT_SND_QUEUE), pp_ai(cmd != NULL ? nat_map_n64(cmd) : 0u), pp_ai(0));
}

/* takes the Controller Pak lock (the serial interface queue of nat_host.h, made on first use); `message_addr` is not used */
static inline void nat_pak_lock_take(u32 message_addr)
{
    (void)message_addr;
    if (siq_created == 0) {
        siq_created = 1;
        nat_lock_create(NAT_LOCK_PAK);
    }
    nat_lock_take(NAT_LOCK_PAK);
}

static inline void nat_pak_lock_release(void) { nat_lock_give(NAT_LOCK_PAK); }

#endif

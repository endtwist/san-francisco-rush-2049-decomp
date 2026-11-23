/*
 * voice_release — releases (frees) a voice by handle.
 *
 * Under the sound command lock, looks the handle up and does nothing if it is stale. Otherwise unlocks and runs snd_free, which posts the free
 * command for the sound to the sound thread queue.
 *
 * ROM: 0x800BF024 (128 bytes)
 */
#include "native/types.h"
#include "native/nat_host.h"

void pp_snd_free(s32 h);                           /* audio/snd_free.c */
SndNode *pp_snd_handle_lookup(s32 h);   /* audio/snd_handle_lookup.c */

void pp_voice_release(s32 h)
{
    SndNode *node;
    nat_snd_lock_take();
    node = pp_snd_handle_lookup(h);
    if (node == NULL) {
        nat_snd_lock_give();
        return;
    }
    nat_snd_lock_give();
    pp_snd_free(h);
}

/*
 * voice_release — releases (frees) a voice by handle.
 *
 * Under the sound command lock, looks the handle up and does nothing if it is stale. Otherwise unlocks and runs snd_free, which posts the free
 * command for the sound to the sound thread queue.
 *
 * ROM: 0x800BF024 (128 bytes)
 */
#include "native/types.h"
#include "native/host.h"

void snd_free(s32 h);                           /* audio/snd_free.c */
SndNode *snd_handle_lookup(s32 h);   /* audio/snd_handle_lookup.c */

void voice_release(s32 h)
{
    SndNode *node;
    snd_mutex_take();
    node = snd_handle_lookup(h);
    if (node == NULL) {
        snd_mutex_give();
        return;
    }
    snd_mutex_give();
    snd_free(h);
}

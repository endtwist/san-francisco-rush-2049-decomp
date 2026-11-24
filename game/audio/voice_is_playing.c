/*
 * voice_is_playing — tells whether a voice handle is playing.
 *
 * Takes the sound lock, looks the handle up in the sound node table and returns 0 if it is stale. Otherwise releases the lock and returns
 * voice_playing_check(handle), which takes the lock again.
 *
 * ROM: 0x800BF148 (128 bytes)
 */
#include "native/types.h"
#include "native/nat_host.h"

SndNode *pp_snd_handle_lookup(s32 h);   /* audio/snd_handle_lookup.c */
s32 pp_voice_playing_check(s32 h);      /* audio/voice_playing_check.c */

s32 pp_voice_is_playing(s32 h)
{
    SndNode *node;

    nat_snd_lock_take();
    node = pp_snd_handle_lookup(h);
    nat_snd_lock_give();
    if (node == NULL)
        return 0;
    return pp_voice_playing_check(h);
}

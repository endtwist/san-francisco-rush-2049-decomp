/*
 * voice_release — releases (frees) a voice by handle.
 *
 * Under the sound command lock, looks the handle up and does nothing
 * if it is stale. Otherwise calls the empty slot hook, unlocks and runs
 * snd_free: under the lock it takes a command from the
 * pool arr_80142DD8 (snd_cmd_alloc: the first unused of
 * 128 24-byte slots), sets it to type 6 (free sound) for the node, counts
 * it in the node's message count (+26), then posts it to the sound thread
 * queue.
 *
 * ROM: 0x800BF024 (128 bytes)
 * Native: snd_handle_lookup and snd_free are called directly.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_host.h"

void pp_voice_release(s32 h);
void pp_snd_free(s32 h);                           /* audio/snd_free.c */
heap_800992AC_5440 *pp_snd_handle_lookup(s32 h);   /* audio/snd_handle_lookup.c */

void pp_voice_release(s32 h)
{
    heap_800992AC_5440 *node;
    nat_snd_lock_take();
    node = pp_snd_handle_lookup(h);
    if (node == NULL) {
        nat_snd_lock_give();
        return;
    }
    nat_snd_lock_give();
    pp_snd_free(h);
}

PPRet pp_thunk_voice_release(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_voice_release((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_voice_release = { "voice_release", 0x800BF024u, "i", 'v', 32, pp_thunk_voice_release, 'g' };

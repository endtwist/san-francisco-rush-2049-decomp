/*
 * music_stop — stops the current song and releases its resources.
 *
 * If a song is playing (handle 0x8011EAA0 is not -1), stops its sequence with
 * sndSeqStop, pops its sound group with sndPopGroup, releases the resource slot
 * held in 0x80151AD4 and sets the handle to -1.
 *
 * ROM: 0x80096238 (80 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"

void pp_sndSeqStop(u32 identifier);
s32 pp_sndPopGroup(void);
void res_slot_release(s32 i);   /* race/res_slot_release.c */
void pp_music_stop(void);

void pp_music_stop(void)
{
    if (music.song_handle != -1) {
        s32 handle = music.song_handle;
        pp_sndSeqStop((u32)handle);
        (void)pp_sndPopGroup();
        res_slot_release(music_80151A6C.resource_slot);
        music.song_handle = -1;
    }
}

PPRet pp_thunk_music_stop(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_music_stop();
    return r;
}
const PPPortInfo pp_info_music_stop = { "music_stop", 0x80096238u, "", 'v', 32, pp_thunk_music_stop, 'g' };

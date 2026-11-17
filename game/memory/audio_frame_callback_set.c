/*
 * audio_frame_callback_set — installs the audio frame callback pointer.
 *
 * Stores arg0 to the word at 0x8011EAA8 (cb_frame), the audio thread's per-frame
 * callback slot, and returns 0.
 *
 * ROM: 0x8010FC60 (16 bytes)
 */
#include "pp_rt.h"

s32 pp_audio_frame_callback_set(s32 arg0);

/* audio_frame_callback_set @ 0x8010FC60 */
s32 pp_audio_frame_callback_set(s32 arg0)
{
    {
        pp_st_s32(0x8011EAA8u, arg0);
        return 0;
    }
}

PPRet pp_thunk_audio_frame_callback_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_audio_frame_callback_set((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_audio_frame_callback_set = { "audio_frame_callback_set", 0x8010FC60u, "i", 'i', 32, pp_thunk_audio_frame_callback_set, 'g' };

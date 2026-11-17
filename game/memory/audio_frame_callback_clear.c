/*
 * audio_frame_callback_clear — clears the audio frame callback pointer.
 *
 * Stores 0 to the word at 0x8011EAA8 (cb_frame), the audio thread's per-frame
 * callback slot, so no callback runs. The argument is ignored.
 *
 * ROM: 0x8010FC70 (16 bytes)
 */
#include "pp_rt.h"

void pp_audio_frame_callback_clear(s32 arg0);

/* audio_frame_callback_clear @ 0x8010FC70 */
void pp_audio_frame_callback_clear(s32 arg0)
{
    {
        pp_st_s32(0x8011EAA8u, 0);
    }
}

PPRet pp_thunk_audio_frame_callback_clear(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_audio_frame_callback_clear((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_audio_frame_callback_clear = { "audio_frame_callback_clear", 0x8010FC70u, "i", 'v', 32, pp_thunk_audio_frame_callback_clear, 'g' };

/*
 * audio_frame_callback_clear — clears the audio frame callback pointer.
 *
 * Stores 0 to the word at 0x8011EAA8 (cb_frame), the audio thread's per-frame
 * callback slot, so no callback runs. The argument is ignored.
 *
 * ROM: 0x8010FC70 (16 bytes)
 * Native: cb_frame holds the callback's ROM address as a u32 in the model; it becomes a function pointer when the model types it (ptrfield).
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"

void pp_audio_frame_callback_clear(s32 arg0);

/* Clears the per-frame audio callback (cb_frame); the argument is not used. */
void pp_audio_frame_callback_clear(s32 arg0)
{
    (void)arg0;
    cb_frame = 0;
}

PPRet pp_thunk_audio_frame_callback_clear(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_audio_frame_callback_clear((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_audio_frame_callback_clear = { "audio_frame_callback_clear", 0x8010FC70u, "i", 'v', 32, pp_thunk_audio_frame_callback_clear, 'g' };

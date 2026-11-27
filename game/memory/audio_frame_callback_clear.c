/*
 * audio_frame_callback_clear — clears the audio frame callback.
 *
 * Stores 0 in cb_frame, the audio thread's per-frame callback slot, so no callback
 * runs. The argument (the callback being removed) is ignored.
 *
 * ROM: 0x8010FC70 (16 bytes)
 */
#include "native/types.h"

void pp_audio_frame_callback_clear(AudioFrameFn unused);

void pp_audio_frame_callback_clear(AudioFrameFn unused)
{
    (void)unused;
    cb_frame = NULL;
}

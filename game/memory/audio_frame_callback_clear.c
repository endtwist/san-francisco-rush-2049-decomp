/*
 * audio_frame_callback_clear — clears the audio frame callback.
 *
 * Stores 0 in cb_frame, the audio thread's per-frame callback slot, so no callback
 * runs. The argument is ignored. cb_frame holds the callback as a u32 word; it becomes a
 * function pointer when the model types it.
 *
 * ROM: 0x8010FC70 (16 bytes)
 */
#include "native/types.h"

void pp_audio_frame_callback_clear(s32 unused);

void pp_audio_frame_callback_clear(s32 unused)
{
    (void)unused;
    cb_frame = NULL;
}

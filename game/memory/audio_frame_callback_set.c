/*
 * audio_frame_callback_set — installs the audio frame callback.
 *
 * Stores arg0 in cb_frame, the audio thread's per-frame callback slot, and returns 0.
 * cb_frame holds the callback as a u32 word; it becomes a function pointer when the model
 * types it.
 *
 * ROM: 0x8010FC60 (16 bytes)
 */
#include "native/types.h"

s32 pp_audio_frame_callback_set(s32 arg0);

s32 pp_audio_frame_callback_set(s32 arg0)
{
    cb_frame = (u32)arg0;
    return 0;
}

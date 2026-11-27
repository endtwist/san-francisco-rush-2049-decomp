/*
 * audio_frame_callback_set — installs the audio frame callback.
 *
 * Stores callback in cb_frame, the audio thread's per-frame callback slot (a function pointer),
 * and returns 0.
 *
 * ROM: 0x8010FC60 (16 bytes)
 */
#include "native/types.h"

s32 pp_audio_frame_callback_set(AudioFrameFn callback);

s32 pp_audio_frame_callback_set(AudioFrameFn callback)
{
    cb_frame = callback;
    return 0;
}

/*
 * audio_frame_callback_set — installs the audio frame callback pointer.
 *
 * Stores arg0 to the word at 0x8011EAA8 (cb_frame), the audio thread's per-frame
 * callback slot, and returns 0.
 *
 * ROM: 0x8010FC60 (16 bytes)
 * Native: cb_frame holds the callback's ROM address as a u32 in the model; it becomes a function pointer when the model types it (ptrfield).
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"

s32 pp_audio_frame_callback_set(s32 arg0);

/* Installs the per-frame audio callback (cb_frame, the callback's address); always returns 0. */
s32 pp_audio_frame_callback_set(s32 arg0)
{
    cb_frame = (u32)arg0;
    return 0;
}

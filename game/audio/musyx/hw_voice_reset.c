/*
 * hw_voice_reset — MusyX hardware layer: clears a voice record.
 *
 * Marks the voice inactive, stores `flags`, sets the pitch step to 4096 and
 * the key-held flag, and zeroes the two groups of four gain fields (last_gain
 * and gain_right to gain_aux).
 *
 * ROM: 0x80011C1C (104 bytes)
 */
#include "native/types.h"
#include "musyx_native.h"
#include "musyx.h"


void pp_hw_voice_reset(u16 index, u16 flags)
{
    AudioState *audio = MX_VOICE(index);
    audio->active = 0;
    audio->flags = flags;
    audio->rate = 4096;
    audio->held = 1;
    audio->last_gain[0] = 0;
    audio->last_gain[1] = 0;
    audio->last_gain[2] = 0;
    audio->last_gain[3] = 0;
    audio->gain_right = 0;
    audio->gain_left = 0;
    audio->gain_span = 0;
    audio->gain_aux = 0;
}

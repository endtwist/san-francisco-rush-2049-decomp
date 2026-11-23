/*
 * voiceInitLastStarted — MusyX synth: marks the last-started voice of every
 * MIDI channel as none (0xFF): 8 sets of 16 channels (last_started_sets) and the
 * 32 external voices (last_started).
 *
 * ROM: 0x800218CC (112 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "musyx_native.h"

void pp_voiceInitLastStarted(void);

void pp_voiceInitLastStarted(void)
{
    s32 i;
    for (i = 0; i < MX_COUNT(last_started_sets); i++) {
        MX_CHECK(i, last_started_sets);
        last_started_sets[i] = 255;
    }
    for (i = 0; i < MX_COUNT(last_started); i++) {
        MX_CHECK(i, last_started);
        last_started[i].voice_index = 255;
    }
}

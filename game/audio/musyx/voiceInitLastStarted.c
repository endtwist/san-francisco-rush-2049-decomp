/*
 * voiceInitLastStarted — MusyX synth: marks the last-started voice of every
 * MIDI channel as none (0xFF): 8 sets of 16 channels at 0x80056160 and the
 * 32 external voices at 0x800561E0.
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

PPRet pp_thunk_voiceInitLastStarted(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_voiceInitLastStarted();
    return r;
}
const PPPortInfo pp_info_voiceInitLastStarted = { "voiceInitLastStarted", 0x800218CCu, "", 'v', 32, pp_thunk_voiceInitLastStarted, 'g' };

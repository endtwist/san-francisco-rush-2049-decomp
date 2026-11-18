/*
 * voiceInitLastStarted — MusyX synth: marks the last-started voice of every
 * MIDI channel as none (0xFF): 8 sets of 16 channels at 0x80056160 and the
 * 32 external voices at 0x800561E0.
 *
 * ROM: 0x800218CC (112 bytes)
 */
#include "pp_rt.h"
#include "state.h"

void pp_voiceInitLastStarted(void);

void pp_voiceInitLastStarted(void)
{
    {
        u32 row;
        u32 index;
        for (row = 0; row < 8; row++)
            {
                for (index = 0; index < 16; index++)
                    {
                        pp_st_u8(0x80056160u + row * 16u + index * 1u, 255);
                    }
            }
        for (index = 0; index < 32; index++)
            {
                ST(last_started, index, voice_index, 255);
            }
    }
}

PPRet pp_thunk_voiceInitLastStarted(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_voiceInitLastStarted();
    return r;
}
const PPPortInfo pp_info_voiceInitLastStarted = { "voiceInitLastStarted", 0x800218CCu, "", 'v', 32, pp_thunk_voiceInitLastStarted, 'g' };

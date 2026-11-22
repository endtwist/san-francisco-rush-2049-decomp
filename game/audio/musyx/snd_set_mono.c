/*
 * snd_set_mono — MusyX API: stores the output mode byte (synth.mono);
 * non-zero selects mono, which makes the voice update force centre pan and
 * surround pan 0.
 *
 * ROM: 0x80020518 (16 bytes)
 */
#include "pp_rt.h"
#include "state.h"

void pp_snd_set_mono(u8 value);

void pp_snd_set_mono(u8 value)
{
    {
        ST(g_synth.mono, value);
    }
}

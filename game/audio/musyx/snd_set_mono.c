/*
 * snd_set_mono — MusyX API: stores the output mode byte (0x8004F2F8);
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

PPRet pp_thunk_snd_set_mono(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_snd_set_mono((u8)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_snd_set_mono = { "snd_set_mono", 0x80020518u, "i", 'v', 32, pp_thunk_snd_set_mono, 'g' };

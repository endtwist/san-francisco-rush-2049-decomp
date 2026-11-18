/*
 * audio_shutdown — shuts down the voices, stops the music and silences MusyX.
 *
 * Calls voices_shutdown, music_stop with the s32 at 0x80151A6C and sndSilence,
 * then polls sndIsIdle until it returns non-zero (the audio thread has idled
 * every voice).
 *
 * ROM: 0x800A4C54 (84 bytes)
 */
#include "pp_rt.h"
#include "state.h"
#include "rom_calls.h"

void pp_audio_shutdown(void);

void pp_audio_shutdown(void)
{
    {
        voices_shutdown();
        pp_call_v(0x80096238u, "i", "music_stop", 1, pp_ai((u32)LD(g_music.current_song)));
        sndSilence();
        if (sndIsIdle() == 0)
            {
                do
                    {
                        pp_spin();   /* ROM: jal sndIsIdle / beq back until the audio thread idles every voice */
                    }
                while (sndIsIdle() == 0);
            }
    }
}

PPRet pp_thunk_audio_shutdown(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_audio_shutdown();
    return r;
}
const PPPortInfo pp_info_audio_shutdown = { "audio_shutdown", 0x800A4C54u, "", 'v', 32, pp_thunk_audio_shutdown, 'g' };

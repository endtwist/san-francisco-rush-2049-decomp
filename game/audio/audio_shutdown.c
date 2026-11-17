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

void pp_audio_shutdown(void);

void pp_audio_shutdown(void)
{
    {
        pp_call_v(0x800A4B6Cu, "", "voices_shutdown", 0);
        pp_call_v(0x80096238u, "i", "music_stop", 1, pp_ai((u32)pp_ld_s32(0x80151A6Cu)));
        (s32)pp_call_i(0x80020274u, "", "sndSilence", 0);
        if ((s32)pp_call_i(0x800202C4u, "", "sndIsIdle", 0) == 0)
            {
                do
                    {
                        pp_spin();   /* ROM: jal sndIsIdle / beq back until the audio thread idles every voice */
                    }
                while ((s32)pp_call_i(0x800202C4u, "", "sndIsIdle", 0) == 0);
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

/*
 * audio_shutdown — shuts down the voices, stops the music and silences MusyX.
 *
 * Calls voices_shutdown, music_stop and sndSilence directly (the song handle the ROM passes to
 * music_stop is not read by it),
 * then polls sndIsIdle until it returns non-zero (the audio thread has idled
 * every voice).
 *
 * ROM: 0x800A4C54 (84 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"

void pp_voices_shutdown(void);
void pp_music_stop(void);
void pp_sndSilence(void);
u8 pp_sndIsIdle(void);
void pp_audio_shutdown(void);

void pp_audio_shutdown(void)
{
    pp_voices_shutdown();
    pp_music_stop();
    pp_sndSilence();
    while (pp_sndIsIdle() == 0)
        pp_spin();   /* ROM: jal sndIsIdle / beq back until the audio thread idles every voice */
}

PPRet pp_thunk_audio_shutdown(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_audio_shutdown();
    return r;
}
const PPPortInfo pp_info_audio_shutdown = { "audio_shutdown", 0x800A4C54u, "", 'v', 32, pp_thunk_audio_shutdown, 'g' };

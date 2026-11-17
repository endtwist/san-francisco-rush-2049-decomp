/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : init_wait_completion
 *   ROM addr : 0x800A4C54   size: 84 bytes   image: game (0x80086A50)
 *   subsystem: game_loop
 *   source   : SFRush2049-decomp/src/blob/init_wait_completion.c (byte-matched; lock src/blob/init_wait_completion.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/audio/audio_shutdown.c (see docs/058). */
#include "pp_rt.h"

void pp_audio_shutdown(void);

/* init_wait_completion @ 0x800A4C54: mechanically ported by port.py */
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
                        pp_spin();   /* ROM: jal sndIsIdle / beq back until the audio thread idles every voice (docs/118) */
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

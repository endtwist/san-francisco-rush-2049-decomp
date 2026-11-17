/*
 * hw_frame_callback_remove — MusyX hardware layer: unregisters the per-frame
 * callback.
 *
 * Sets the counter at 0x80038362 to the AI buffer count (0x80038292) and
 * waits (pp_spin() lets the other threads run) for the audio thread to count
 * it down to 0, then removes snd_audio_frame (0x80013DEC) through the
 * callback at 0x8003800C.
 *
 * ROM: 0x80014140 (88 bytes)
 */
#include "pp_rt.h"

void pp_hw_frame_callback_remove(void);

void pp_hw_frame_callback_remove(void)
{
    {
        pp_st_s16(0x80038362u, (s16)pp_ld_u16(0x80038292u));
        while (pp_ld_s16(0x80038362u) > 0)
            {
                pp_spin();   /* ROM: lh / bgtzl self on 0x80038362, counted down by the audio thread (docs/119) */
            }
        pp_call_v(pp_ld_u32(0x8003800Cu), "i", "indirect", 1, pp_ai(0x80013DECu));
    }
}

PPRet pp_thunk_hw_frame_callback_remove(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_hw_frame_callback_remove();
    return r;
}
const PPPortInfo pp_info_hw_frame_callback_remove = { "hw_frame_callback_remove", 0x80014140u, "", 'v', 32, pp_thunk_hw_frame_callback_remove, 'g' };

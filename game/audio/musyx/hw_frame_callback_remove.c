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
 * dc-direct: 0x8010FC70=memory/audio_frame_callback_clear.c   (the service hook: musyx_hooks.h)
 */
#include "pp_rt.h"
#include "musyx_hooks.h"
#include "native/types.h"

void pp_hw_frame_callback_remove(void);

void pp_hw_frame_callback_remove(void)
{
    hw.frame_callback_drain = (s16)hw.ai_buffer_count;
    while (hw.frame_callback_drain > 0) {
        pp_spin();   /* ROM: lh / bgtzl self on 0x80038362, counted down by the audio thread */
    }
    pp_audio_frame_callback_clear(0x80013DECu);
}

PPRet pp_thunk_hw_frame_callback_remove(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_hw_frame_callback_remove();
    return r;
}
const PPPortInfo pp_info_hw_frame_callback_remove = { "hw_frame_callback_remove", 0x80014140u, "", 'v', 32, pp_thunk_hw_frame_callback_remove, 'g' };

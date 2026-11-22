/*
 * hw_frame_callback_install — MusyX hardware layer: registers the per-frame
 * callback.
 *
 * Resets the frame state (hw.last_built_index = 0xFFFF, hw.frame_hook and hw.pre_frame_hook =
 * 0) and registers snd_audio_frame (0x80013DEC) through the registration
 * callback stored at hw.frame_callback_install_fn.
 *
 * ROM: 0x800140F8 (72 bytes)
 * dc-direct: 0x8010FC60=memory/audio_frame_callback_set.c   (the service hook: musyx_hooks.h)
 */
#include "pp_rt.h"
#include "musyx_hooks.h"
#include "native/types.h"

void pp_hw_frame_callback_install(void);

void pp_hw_frame_callback_install(void)
{
    hw.last_built_index = 65535;
    hw.frame_hook = 0;
    hw.pre_frame_hook = 0;
    pp_audio_frame_callback_set(0x80013DECu);
}

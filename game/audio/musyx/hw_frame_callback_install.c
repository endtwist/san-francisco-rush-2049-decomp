/*
 * hw_frame_callback_install — MusyX hardware layer: registers the per-frame
 * callback.
 *
 * Resets the frame state (0x80038360 = 0xFFFF, 0x80038020 and 0x80038024 =
 * 0) and registers snd_audio_frame (0x80013DEC) through the registration
 * callback stored at 0x80038008.
 *
 * ROM: 0x800140F8 (72 bytes)
 */
#include "pp_rt.h"
#include "state.h"

void pp_hw_frame_callback_install(void);

void pp_hw_frame_callback_install(void)
{
    {
        ST(g_hw.last_built_index, 65535);
        ST(g_hw.frame_hook, 0);
        ST(g_hw.pre_frame_hook, 0);
        pp_call_v(LD(g_hw.frame_callback_install_fn), "i", "indirect", 1, pp_ai(0x80013DECu));
    }
}

PPRet pp_thunk_hw_frame_callback_install(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_hw_frame_callback_install();
    return r;
}
const PPPortInfo pp_info_hw_frame_callback_install = { "hw_frame_callback_install", 0x800140F8u, "", 'v', 32, pp_thunk_hw_frame_callback_install, 'g' };

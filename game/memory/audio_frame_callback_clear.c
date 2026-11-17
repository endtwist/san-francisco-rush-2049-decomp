/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : audio_frame_callback_clear
 *   ROM addr : 0x8010FC70   size: 16 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_8010FC70.c (byte-matched; lock src/blob/func_8010FC70.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/memory/audio_frame_callback_clear.c (see docs/058). */
#include "pp_rt.h"

void pp_audio_frame_callback_clear(s32 arg0);

/* audio_frame_callback_clear @ 0x8010FC70: mechanically ported by port.py */
void pp_audio_frame_callback_clear(s32 arg0)
{
    {
        pp_st_s32(0x8011EAA8u, 0);
    }
}

PPRet pp_thunk_audio_frame_callback_clear(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_audio_frame_callback_clear((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_audio_frame_callback_clear = { "audio_frame_callback_clear", 0x8010FC70u, "i", 'v', 32, pp_thunk_audio_frame_callback_clear, 'g' };

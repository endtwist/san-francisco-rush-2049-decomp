/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : audio_frame_callback_set
 *   ROM addr : 0x8010FC60   size: 16 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_8010FC60.c (byte-matched; lock src/blob/func_8010FC60.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/memory/audio_frame_callback_set.c (see docs/058). */
#include "pp_rt.h"

s32 pp_audio_frame_callback_set(s32 arg0);

/* audio_frame_callback_set @ 0x8010FC60: mechanically ported by port.py */
s32 pp_audio_frame_callback_set(s32 arg0)
{
    {
        pp_st_s32(0x8011EAA8u, arg0);
        return 0;
    }
}

PPRet pp_thunk_audio_frame_callback_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_audio_frame_callback_set((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_audio_frame_callback_set = { "audio_frame_callback_set", 0x8010FC60u, "i", 'i', 32, pp_thunk_audio_frame_callback_set, 'g' };

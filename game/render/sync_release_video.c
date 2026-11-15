/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : sync_release_video
 *   ROM addr : 0x8008A6D0   size: 44 bytes   image: game (0x80086A50)
 *   subsystem: audio
 *   source   : SFRush2049-decomp/src/blob/sync_release_video.c (byte-matched; lock src/blob/sync_release_video.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/sync_release_video.c (see docs/058). */
#include "pp_rt.h"

void pp_sync_release_video(void);

/* sync_release_video @ 0x8008A6D0: mechanically ported by port.py */
void pp_sync_release_video(void)
{
    {
        ((s32)pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai((u32)(((u32)(0x801497D0u)))), pp_ai((u32)((((u32)(0))))), pp_ai((u32)(0))));
    }
}

PPRet pp_thunk_sync_release_video(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_sync_release_video();
    return r;
}
const PPPortInfo pp_info_sync_release_video = { "sync_release_video", 0x8008A6D0u, "", 'v', 32, pp_thunk_sync_release_video, 'g' };

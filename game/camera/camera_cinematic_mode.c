/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : camera_cinematic_mode
 *   ROM addr : 0x800BE4B4   size: 60 bytes   image: game (0x80086A50)
 *   subsystem: camera
 *   source   : SFRush2049-decomp/src/blob/camera_cinematic_mode.c (byte-matched; lock src/blob/camera_cinematic_mode.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/camera_cinematic_mode.c (see docs/058). */
#include "pp_rt.h"

void pp_camera_cinematic_mode(s16 arg0, s16 arg1, s32 arg2, u32 arg3);

/* camera_cinematic_mode @ 0x800BE4B4: mechanically ported by port.py */
void pp_camera_cinematic_mode(s16 arg0, s16 arg1, s32 arg2, u32 arg3)
{
    {
        pp_call_v(0x800B74A0u, "i", "dispatch_handler", 1, pp_ai((u32)(arg2)));
        pp_call_v(0x800B71D4u, "iii", "state_utility", 3, pp_ai((u32)(arg0)), pp_ai((u32)(((s32)(arg1)))), pp_ai((u32)(arg3)));
    }
}

PPRet pp_thunk_camera_cinematic_mode(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_camera_cinematic_mode((s16)a[0].v.i, (s16)a[1].v.i, (s32)a[2].v.i, (u32)a[3].v.i);
    return r;
}
const PPPortInfo pp_info_camera_cinematic_mode = { "camera_cinematic_mode", 0x800BE4B4u, "iiii", 'v', 32, pp_thunk_camera_cinematic_mode, 'g' };

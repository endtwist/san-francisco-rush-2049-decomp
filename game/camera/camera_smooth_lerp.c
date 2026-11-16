/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : camera_smooth_lerp
 *   ROM addr : 0x800AF51C   size: 196 bytes   image: game (0x80086A50)
 *   subsystem: camera
 *   source   : SFRush2049-decomp/src/blob/camera_smooth_lerp.c (byte-matched; lock src/blob/camera_smooth_lerp.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/camera_smooth_lerp.c (see docs/058). */
#include "pp_rt.h"

void pp_camera_smooth_lerp(void);

/* camera_smooth_lerp @ 0x800AF51C: mechanically ported by port.py */
void pp_camera_smooth_lerp(void)
{
    {
        s16 i;
        u32 p;
        u32 p2;
        u32 p3;
        (p = (u32)(((u32)((0x8013C238u)))));
        for ((i = (s16)(((s16)(0)))); (((s32)(i)) < 50); (i++))
            {
                pp_st_s32((((u32)((((u32)(p) + (u32)((((s32)(i)) * 4)) * 1u))))), ((s32)(pp_call_i(0x800A7D6Cu, "", "func_800A7D6C", 0))));
            }
        (p2 = (u32)(((u32)((0x80154FD8u)))));
        (p3 = (u32)(((u32)((0x80154660u)))));
        for ((i = (s16)(((s16)(0)))); (((s32)(i)) < 6); (i++))
            {
                pp_st_s32((((u32)((((u32)(p2) + (u32)(((((s32)(i)) * 60))) * 1u))))), (-1));
                pp_st_s32((((u32)((((u32)(((u32)(p3) + (u32)((((s32)(i)) * 400)) * 1u)) + (u32)(336) * 1u))))), (-1));
                pp_st_s32((((u32)((((u32)(p3) + (u32)((((s32)(i)) * 400)) * 1u))))), (-1));
                pp_st_s32((((u32)((((u32)(((u32)(p3) + (u32)((((s32)(i)) * 400)) * 1u)) + (u32)(84) * 1u))))), (-1));
                pp_st_s32((((u32)((((u32)(((u32)(p3) + (u32)((((s32)(i)) * 400)) * 1u)) + (u32)(168) * 1u))))), (-1));
                pp_st_s32((((u32)((((u32)(((u32)(p3) + (u32)((((s32)(i)) * 400)) * 1u)) + (u32)(252) * 1u))))), (-1));
            }
        pp_st_s16(0x8013C094u, ((s16)(0)));
    }
}

PPRet pp_thunk_camera_smooth_lerp(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_camera_smooth_lerp();
    return r;
}
const PPPortInfo pp_info_camera_smooth_lerp = { "camera_smooth_lerp", 0x800AF51Cu, "", 'v', 32, pp_thunk_camera_smooth_lerp, 'g' };

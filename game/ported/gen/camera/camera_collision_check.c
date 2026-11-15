/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : camera_collision_check
 *   ROM addr : 0x800AEFE0   size: 132 bytes   image: game (0x80086A50)
 *   subsystem: camera
 *   source   : SFRush2049-decomp/src/blob/camera_collision_check.c (byte-matched; lock src/blob/camera_collision_check.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/camera_collision_check.c (see docs/058). */
#include "pp_rt.h"

s32 pp_camera_collision_check(u32 first, s32 second, f32 x, f32 y, f32 z, f32 scalar, s32 index, s32 mode, s32 flags, u8 final);

/* camera_collision_check @ 0x800AEFE0: mechanically ported by port.py */
s32 pp_camera_collision_check(u32 first, s32 second, f32 x, f32 y, f32 z, f32 scalar, s32 index, s32 mode, s32 flags, u8 final)
{
    {
        if ((!pp_ld_s8(0x8010FFC0u)))
            return (-1);
        if ((index == (-1)))
            return (-1);
        return ((s32)pp_call_i(0x800AED64u, "iiffffiiii", "camera_target_track", 10, pp_ai((u32)(first)), pp_ai((u32)(second)), pp_af(x), pp_af(y), pp_af(z), pp_af(scalar), pp_ai((u32)(index)), pp_ai((u32)(mode)), pp_ai((u32)(flags)), pp_ai((u32)(final))));
    }
}

PPRet pp_thunk_camera_collision_check(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_camera_collision_check((u32)a[0].v.i, (s32)a[1].v.i, (f32)a[2].v.f, (f32)a[3].v.f, (f32)a[4].v.f, (f32)a[5].v.f, (s32)a[6].v.i, (s32)a[7].v.i, (s32)a[8].v.i, (u8)a[9].v.i);
    return r;
}
const PPPortInfo pp_info_camera_collision_check = { "camera_collision_check", 0x800AEFE0u, "iiffffiiii", 'i', 32, pp_thunk_camera_collision_check, 'g' };

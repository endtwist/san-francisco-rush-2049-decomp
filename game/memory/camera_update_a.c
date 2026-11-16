/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : camera_update_a
 *   ROM addr : 0x80098574   size: 128 bytes   image: game (0x80086A50)
 *   subsystem: camera
 *   source   : SFRush2049-decomp/src/blob/camera_update_a.c (byte-matched; lock src/blob/camera_update_a.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/camera_update_a.c (see docs/058). */
#include "pp_rt.h"

void pp_camera_update_a(s32 arg0, u32 n, u32 count, u32 fn);

/* camera_update_a @ 0x80098574: mechanically ported by port.py */
void pp_camera_update_a(s32 arg0, u32 n, u32 count, u32 fn)
{
    {
        if ((n != ((u32)(0))))
            {
                pp_camera_update_a(arg0, pp_ld_u32((n + 0 /*Node.child*/)), count, fn);
                pp_call_v((u32)(fn), "ii", "indirect", 2, pp_ai((u32)(n)), pp_ai((u32)(pp_ld_s32(count))));
                ({ u32 _t1 = count; s32 _o = pp_ld_s32(_t1); s32 _n = (s32)(_o + 1); pp_st_s32(_t1, _n); _o; });
                pp_camera_update_a(arg0, pp_ld_u32((n + 4 /*Node.next*/)), count, fn);
            }
    }
}

PPRet pp_thunk_camera_update_a(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_camera_update_a((s32)a[0].v.i, (u32)a[1].v.i, (u32)a[2].v.i, (u32)a[3].v.i);
    return r;
}
const PPPortInfo pp_info_camera_update_a = { "camera_update_a", 0x80098574u, "iiii", 'v', 32, pp_thunk_camera_update_a, 'g' };

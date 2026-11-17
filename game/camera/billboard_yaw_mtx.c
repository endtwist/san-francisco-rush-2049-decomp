/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : billboard_yaw_mtx
 *   ROM addr : 0x8009E9D8   size: 144 bytes   image: game (0x80086A50)
 *   subsystem: physics
 *   source   : SFRush2049-decomp/src/blob/func_8009E9D8.c (byte-matched; lock src/blob/func_8009E9D8.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/camera/billboard_yaw_mtx.c (see docs/058). */
#include "pp_rt.h"

void pp_billboard_yaw_mtx(u32 m);

/* billboard_yaw_mtx @ 0x8009E9D8: mechanically ported by port.py */
void pp_billboard_yaw_mtx(u32 m)
{
    {
        f32 a;
        f32 b;
        f32 len;
        a = pp_ld_f32(0x801613F0u + 2 * 4u);
        b = pp_ld_f32(0x801613F0u + 10 * 4u);
        len = sqrtf(a * a + b * b);
        if (len < pp_ld_f32(0x80123B00u))
            {
                a = 0.0f;
                b = 1.0f;
            }
        else
            {
                a = a / len;
                b = b / len;
            }
        pp_st_f32(m + 0 * 4u, -b);
        pp_st_f32(m + 4 * 4u, 0.0f);
        pp_st_f32(m + 8 * 4u, -a);
        pp_st_f32(m + 1 * 4u, 0.0f);
        pp_st_f32(m + 9 * 4u, 0.0f);
        pp_st_f32(m + 2 * 4u, a);
        pp_st_f32(m + 6 * 4u, 0.0f);
        pp_st_f32(m + 10 * 4u, -b);
        pp_st_f32(m + 5 * 4u, 1.0f);
    }
}

PPRet pp_thunk_billboard_yaw_mtx(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_billboard_yaw_mtx(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_billboard_yaw_mtx = { "billboard_yaw_mtx", 0x8009E9D8u, "i", 'v', 32, pp_thunk_billboard_yaw_mtx, 'g' };

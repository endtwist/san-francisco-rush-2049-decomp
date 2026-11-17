/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : camera_update_b
 *   ROM addr : 0x80098620   size: 144 bytes   image: game (0x80086A50)
 *   subsystem: camera
 *   source   : SFRush2049-decomp/src/blob/camera_update_b.c (byte-matched; lock src/blob/camera_update_b.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/memory/camera_update_b.c (see docs/058). */
#include "pp_rt.h"

void pp_camera_update_b(u32 t, u32 pp, u32 n);

/* camera_update_b @ 0x80098620: mechanically ported by port.py */
void pp_camera_update_b(u32 t, u32 pp, u32 n)
{
    {
        while (1)
            {
                if (pp_ld_u32(pp) == 0)
                    {
                        pp_st_u32(pp, n);
                        pp_st_u32(n + 0 /*Node.left*/, 0);
                        pp_st_u32(pp_ld_u32(pp) + 4 /*Node.right*/, 0);
                        pp_st_s32(t + 4 /*.count*/, pp_ld_s32(t + 4 /*.count*/) + 1);
                        return;
                    }
                if ((s32)pp_call_i(pp_ld_u32(t + 0 /*.cmp*/), "ii", "indirect", 2, pp_ai(n), pp_ai(pp_ld_u32(pp))) < 0)
                    {
                        pp = pp_ld_u32(pp) + 0 /*Node.left*/;
                    }
                else
                    {
                        pp = pp_ld_u32(pp) + 4 /*Node.right*/;
                    }
            }
    }
}

PPRet pp_thunk_camera_update_b(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_camera_update_b(a[0].v.i, a[1].v.i, a[2].v.i);
    return r;
}
const PPPortInfo pp_info_camera_update_b = { "camera_update_b", 0x80098620u, "iii", 'v', 32, pp_thunk_camera_update_b, 'g' };

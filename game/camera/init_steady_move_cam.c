/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : init_steady_move_cam
 *   ROM addr : 0x800FAD50   size: 144 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800FAD50.c (byte-matched; lock src/blob/func_800FAD50.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/camera/init_steady_move_cam.c (see docs/058). */
#include "pp_rt.h"

void pp_init_steady_move_cam(u32 o);

/* init_steady_move_cam @ 0x800FAD50: mechanically ported by port.py */
void pp_init_steady_move_cam(u32 o)
{
    PP_FRAME(_fp, 48);
    {
        pp_st_f32(_fp + 0 + 0 * 4u, (pp_ld_f32(o + 0 /*.f*/ + 2 * 4u) + pp_ld_f32(o + 0 /*.f*/ + 17 * 4u) * 8.0e1f) + pp_ld_f32(o + 0 /*.f*/ + 11 * 4u) * 2.0e1f);
        pp_st_f32(_fp + 0 + 1 * 4u, pp_ld_f32(o + 0 /*.f*/ + 3 * 4u) + 5.0f);
        pp_st_f32(_fp + 0 + 2 * 4u, (pp_ld_f32(o + 0 /*.f*/ + 4 * 4u) + pp_ld_f32(o + 0 /*.f*/ + 19 * 4u) * 8.0e1f) + pp_ld_f32(o + 0 /*.f*/ + 13 * 4u) * 2.0e1f);
        pp_call_v(0x800E95DCu, "iiii", "steady_move_cam", 4, pp_ai(0), pp_ai(o), pp_ai(_fp + 0), pp_ai(_fp + 12));
    }
}

PPRet pp_thunk_init_steady_move_cam(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_init_steady_move_cam(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_init_steady_move_cam = { "init_steady_move_cam", 0x800FAD50u, "i", 'v', 32, pp_thunk_init_steady_move_cam, 'g' };

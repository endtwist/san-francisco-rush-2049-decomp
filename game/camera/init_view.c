/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : render_post_process
 *   ROM addr : 0x800FADE0   size: 260 bytes   image: game (0x80086A50)
 *   subsystem: render
 *   source   : SFRush2049-decomp/src/blob/render_post_process.c (byte-matched; lock src/blob/render_post_process.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/camera/init_view.c (see docs/058). */
#include "pp_rt.h"

void pp_init_view(void);

/* render_post_process @ 0x800FADE0: mechanically ported by port.py */
void pp_init_view(void)
{
    {
        s32 i;
        u32 b;
        for (i = 0; i < pp_ld_s16(0x80151AD0u); i++)
            {
                b = 0x80152818u + pp_ld_u8(0x80150B70u + (u32)i * 152u + 148 /*.idx*/) * 952u;
                pp_st_u8(b + 860 /*.f860*/, (u8)i);
                pp_call_v(0x800E9234u, "i", "init_view3", 1, pp_ai(b));
                pp_st_u8(b + 861 /*.f861*/, 7);
                pp_call_v(0x800FAD50u, "i", "init_steady_move_cam", 1, pp_ai(b));
                pp_st_f32(0x801106B4u + (u32)i * 4u, 0.0f);
            }
        for (i = 0; i < 6; i++)
            {
                pp_st_u8(0x80110680u + (u32)i * 1u, 0);
            }
    }
}

PPRet pp_thunk_init_view(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_init_view();
    return r;
}
const PPPortInfo pp_info_init_view = { "init_view", 0x800FADE0u, "", 'v', 32, pp_thunk_init_view, 'g' };

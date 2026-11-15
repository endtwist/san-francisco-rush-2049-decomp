/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : render_post_process
 *   ROM addr : 0x800FADE0   size: 260 bytes   image: game (0x80086A50)
 *   subsystem: render
 *   source   : SFRush2049-decomp/src/blob/render_post_process.c (byte-matched; lock src/blob/render_post_process.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/render_post_process.c (see docs/058). */
#include "pp_rt.h"

void pp_render_post_process(void);

/* render_post_process @ 0x800FADE0: mechanically ported by port.py */
void pp_render_post_process(void)
{
    {
        s32 i;
        u32 b;
        for ((i = (s32)(0)); (i < ((s32)(pp_ld_s16(0x80151AD0u)))); (i++))
            {
                (b = (u32)((0x80152818u + (u32)(pp_ld_u8(((0x80150B70u + (u32)(i) * 152u) + 148 /*.idx*/))) * 952u)));
                pp_st_u8((b + 860 /*.f860*/), ((u8)(i)));
                pp_call_v(0x800E9234u, "i", "func_800E9234", 1, pp_ai((u32)(b)));
                pp_st_u8((b + 861 /*.f861*/), ((u8)(7)));
                pp_call_v(0x800FAD50u, "i", "func_800FAD50", 1, pp_ai((u32)(b)));
                pp_st_f32((0x801106B4u + (u32)(i) * 4u), 0x0.0p+0f);
            }
        for ((i = (s32)(0)); (i < 6); (i++))
            {
                pp_st_u8((0x80110680u + (u32)(i) * 1u), ((u8)(0)));
            }
    }
}

PPRet pp_thunk_render_post_process(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_render_post_process();
    return r;
}
const PPPortInfo pp_info_render_post_process = { "render_post_process", 0x800FADE0u, "", 'v', 32, pp_thunk_render_post_process, 'g' };

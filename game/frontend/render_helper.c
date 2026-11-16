/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : render_helper
 *   ROM addr : 0x800B65B4   size: 232 bytes   image: game (0x80086A50)
 *   subsystem: render
 *   source   : SFRush2049-decomp/src/blob/render_helper.c (byte-matched; lock src/blob/render_helper.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/render_helper.c (see docs/058). */
#include "pp_rt.h"

void pp_render_helper(f32 value);

/* render_helper @ 0x800B65B4: mechanically ported by port.py */
void pp_render_helper(f32 value)
{
    {
        pp_st_f32(0x80114744u, value);
        if ((value > 0x0.0p+0f))
            {
                ({ u32 _t1 = 0x80149B88u; pp_st_u32(_t1, (u32)((u32)pp_ld_u32(_t1) | (u32)(((u32)(16))))); });
                pp_call_v(0x8008A644u, "i", "func_8008A644", 1, pp_ai((u32)(((u16)(pp_f2i_u32(value))))));
            }
        else
            {
                ({ u32 _t2 = 0x80149B88u; pp_st_u32(_t2, (u32)((u32)pp_ld_u32(_t2) & (u32)(((u32)((~16)))))); });
            }
    }
}

PPRet pp_thunk_render_helper(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_render_helper((f32)a[0].v.f);
    return r;
}
const PPPortInfo pp_info_render_helper = { "render_helper", 0x800B65B4u, "f", 'v', 32, pp_thunk_render_helper, 'g' };

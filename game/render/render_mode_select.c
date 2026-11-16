/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : render_mode_select
 *   ROM addr : 0x8008E19C   size: 208 bytes   image: game (0x80086A50)
 *   subsystem: frontend
 *   source   : SFRush2049-decomp/src/blob/render_mode_select.c (byte-matched; lock src/blob/render_mode_select.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/render_mode_select.c (see docs/058). */
#include "pp_rt.h"

void pp_render_mode_select(s16 a, s16 b);

/* render_mode_select @ 0x8008E19C: mechanically ported by port.py */
void pp_render_mode_select(s16 a, s16 b)
{
    {
        if ((((s32)(b)) < 0))
            {
                if ((((s32)(pp_ld_s16(0x8015B254u))) < 0))
                    {
                        pp_st_s16(0x8015B254u, a);
                    }
                else
                    {
                        pp_st_s16(((0x8012E700u + (u32)(((s32)pp_call_i(0x8008E144u, "i", "func_8008E144", 1, pp_ai((u32)(((s32)(pp_ld_s16(0x8015B254u)))))))) * 68u) + 24 /*.s24*/), a);
                    }
            }
        else
            {
                if ((((s32)(pp_ld_s16(((0x8012E700u + (u32)(b) * 68u) + 22 /*.s22*/)))) == (-1)))
                    {
                        pp_st_s16(((0x8012E700u + (u32)(b) * 68u) + 22 /*.s22*/), a);
                    }
                else
                    {
                        pp_st_s16(((0x8012E700u + (u32)(((s32)pp_call_i(0x8008E144u, "i", "func_8008E144", 1, pp_ai((u32)(((s32)(pp_ld_s16(((0x8012E700u + (u32)(b) * 68u) + 22 /*.s22*/))))))))) * 68u) + 24 /*.s24*/), a);
                    }
            }
    }
}

PPRet pp_thunk_render_mode_select(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_render_mode_select((s16)a[0].v.i, (s16)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_render_mode_select = { "render_mode_select", 0x8008E19Cu, "ii", 'v', 32, pp_thunk_render_mode_select, 'g' };

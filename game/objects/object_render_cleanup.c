/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : object_render_cleanup
 *   ROM addr : 0x800C7308   size: 68 bytes   image: game (0x80086A50)
 *   subsystem: objects
 *   source   : SFRush2049-decomp/src/blob/object_render_cleanup.c (byte-matched; lock src/blob/object_render_cleanup.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/object_render_cleanup.c (see docs/058). */
#include "pp_rt.h"

void pp_object_render_cleanup(u32 arg0);

/* object_render_cleanup @ 0x800C7308: mechanically ported by port.py */
void pp_object_render_cleanup(u32 arg0)
{
    {
        u32 temp_v0;
        u32 temp_a0;
        (temp_v0 = (u32)(pp_ld_u32(arg0)));
        if ((pp_ld_s32(((u32)((((u32)(((u32)(temp_v0))) + (u32)((44)) * 1u))))) != 0))
            {
                (temp_a0 = (u32)(pp_ld_u32(((u32)((((u32)(((u32)(temp_v0))) + (u32)((8)) * 1u)))))));
                if ((temp_a0 != ((u32)((((u32)(0)))))))
                    {
                        pp_call_v(0x800A25C0u, "i", "AdjustSteer", 1, pp_ai((u32)(temp_a0)));
                        pp_st_s32(((u32)((((u32)(((u32)(temp_v0))) + (u32)((44)) * 1u)))), 0);
                    }
            }
    }
}

PPRet pp_thunk_object_render_cleanup(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_object_render_cleanup((u32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_object_render_cleanup = { "object_render_cleanup", 0x800C7308u, "i", 'v', 32, pp_thunk_object_render_cleanup, 'g' };

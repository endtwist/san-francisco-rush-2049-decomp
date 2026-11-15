/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_8010E694
 *   ROM addr : 0x8010E694   size: 152 bytes   image: game (0x80086A50)
 *   subsystem: ai
 *   source   : SFRush2049-decomp/src/blob/func_8010E694.c (byte-matched; lock src/blob/func_8010E694.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_8010E694.c (see docs/058). */
#include "pp_rt.h"

void pp_func_8010E694(u32 arg0, s16 arg1);

/* func_8010E694 @ 0x8010E694: mechanically ported by port.py */
void pp_func_8010E694(u32 arg0, s16 arg1)
{
    PP_FRAME(_fp, 16);
    {
        u32 temp_v0;
        u32 temp_v1;
        s32 reserved;
        if ((((s32)(arg1)) == 0))
            {
                pp_call_v(0x8009079Cu, "ii", "entity_transform_apply", 2, pp_ai((u32)(arg0)), pp_ai((u32)(1)));
                return;
            }
        if ((pp_ld_s32(0x801170FCu) == 0))
            {
                (temp_v1 = (u32)(pp_ld_u32(((u32)((((u32)(((u32)(arg0))) + (u32)((12)) * 1u)))))));
                (temp_v0 = (u32)(pp_ld_u32(((u32)((((u32)(((u32)(temp_v1))) + (u32)((108)) * 1u)))))));
                pp_st_f32(((_fp + 0) + (u32)(0) * 4u), (pp_ld_f32(((u32)((((u32)(((u32)(temp_v0))) + (u32)((0)) * 1u))))) * pp_ld_f32(0x8002EB94u)));
                pp_st_f32(((_fp + 0) + (u32)(1) * 4u), (pp_ld_f32(((u32)((((u32)(((u32)(temp_v0))) + (u32)((4)) * 1u))))) * pp_ld_f32(0x8002EB94u)));
                pp_st_f32(((_fp + 0) + (u32)(2) * 4u), (pp_ld_f32(((u32)((((u32)(((u32)(temp_v0))) + (u32)((8)) * 1u))))) * pp_ld_f32(0x8002EB94u)));
                pp_call_v(0x800D03DCu, "ii", "sound_position_set", 2, pp_ai((u32)((_fp + 0))), pp_ai((u32)(((u32)(((u32)(temp_v1))) + (u32)(20) * 1u))));
            }
    }
}

PPRet pp_thunk_func_8010E694(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_8010E694((u32)a[0].v.i, (s16)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_func_8010E694 = { "func_8010E694", 0x8010E694u, "ii", 'v', 32, pp_thunk_func_8010E694, 'g' };

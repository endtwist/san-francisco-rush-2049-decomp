/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : view_float_tables_reset
 *   ROM addr : 0x800FAEE4   size: 108 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800FAEE4.c (byte-matched; lock src/blob/func_800FAEE4.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/camera/view_float_tables_reset.c (see docs/058). */
#include "pp_rt.h"

void pp_view_float_tables_reset(void);

/* view_float_tables_reset @ 0x800FAEE4: mechanically ported by port.py */
void pp_view_float_tables_reset(void)
{
    {
        s32 i;
        for (i = 0; i < 6; i++)
            {
                pp_st_f32(0x80151510u + (u32)i * 4u, 1.0f);
                pp_st_f32(0x801515D8u + (u32)i * 4u, 1.0f);
            }
    }
}

PPRet pp_thunk_view_float_tables_reset(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_view_float_tables_reset();
    return r;
}
const PPPortInfo pp_info_view_float_tables_reset = { "view_float_tables_reset", 0x800FAEE4u, "", 'v', 32, pp_thunk_view_float_tables_reset, 'g' };

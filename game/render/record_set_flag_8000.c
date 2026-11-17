/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : record_set_flag_8000
 *   ROM addr : 0x8008C874   size: 16 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_8008C874.c (byte-matched; lock src/blob/func_8008C874.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/render/record_set_flag_8000.c (see docs/058). */
#include "pp_rt.h"

void pp_record_set_flag_8000(u32 arg0);

/* record_set_flag_8000 @ 0x8008C874: mechanically ported by port.py */
void pp_record_set_flag_8000(u32 arg0)
{
    {
        pp_st_u16(arg0 + 2 * 1u, (u16)(pp_ld_u16(arg0 + 2 * 1u) | 32768));
    }
}

PPRet pp_thunk_record_set_flag_8000(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_record_set_flag_8000(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_record_set_flag_8000 = { "record_set_flag_8000", 0x8008C874u, "i", 'v', 32, pp_thunk_record_set_flag_8000, 'g' };

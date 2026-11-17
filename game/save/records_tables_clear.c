/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : draw_minimap
 *   ROM addr : 0x800C9404   size: 124 bytes   image: game (0x80086A50)
 *   subsystem: hud
 *   source   : SFRush2049-decomp/src/blob/draw_minimap.c (byte-matched; lock src/blob/draw_minimap.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/save/records_tables_clear.c (see docs/058). */
#include "pp_rt.h"

void pp_records_tables_clear(void);

/* draw_minimap @ 0x800C9404: mechanically ported by port.py */
void pp_records_tables_clear(void)
{
    {
        pp_call_i(0x80002790u, "iii", "memset", 3, pp_ai(0x80150F88u), pp_ai(0), pp_ai(1152u));
        pp_call_i(0x80002790u, "iii", "memset", 3, pp_ai(0x80151410u), pp_ai(0), pp_ai(256u));
        pp_call_i(0x80002790u, "iii", "memset", 3, pp_ai(0x80151578u), pp_ai(0), pp_ai(96u));
        pp_call_i(0x80002790u, "iii", "memset", 3, pp_ai(0x801515F8u), pp_ai(0), pp_ai(24u));
        pp_call_i(0x80002790u, "iii", "memset", 3, pp_ai(0x80151618u), pp_ai(0), pp_ai(112u));
    }
}

PPRet pp_thunk_records_tables_clear(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_records_tables_clear();
    return r;
}
const PPPortInfo pp_info_records_tables_clear = { "records_tables_clear", 0x800C9404u, "", 'v', 32, pp_thunk_records_tables_clear, 'g' };

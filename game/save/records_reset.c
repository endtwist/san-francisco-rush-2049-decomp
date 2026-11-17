/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : records_reset
 *   ROM addr : 0x800C9480   size: 168 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800C9480.c (byte-matched; lock src/blob/func_800C9480.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/save/records_reset.c (see docs/058). */
#include "pp_rt.h"

void pp_records_reset(void);

/* records_reset @ 0x800C9480: mechanically ported by port.py */
void pp_records_reset(void)
{
    {
        s32 i;
        s32 j;
        s32 k;
        pp_call_v(0x800C9404u, "", "records_tables_clear", 0);
        for (i = 0; i < 12; i++)
            for (j = 0; j < 3; j++)
                for (k = 0; k < 5; k++)
                    pp_st_s32(0x80151690u + (u32)i * 60u + 0 /*Table.value*/ + (u32)j * 20u + (u32)k * 4u, -1);
        pp_call_i(0x80002790u, "iii", "memset", 3, pp_ai(0x80151968u), pp_ai(0), pp_ai(260));
        pp_call_i(0x80002790u, "iii", "memset", 3, pp_ai(0x80151A78u), pp_ai(0), pp_ai(40));
    }
}

PPRet pp_thunk_records_reset(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_records_reset();
    return r;
}
const PPPortInfo pp_info_records_reset = { "records_reset", 0x800C9480u, "", 'v', 32, pp_thunk_records_reset, 'g' };

/*
 * records_reset — clears the global records.
 *
 * Calls records_tables_clear, fills the record owner table at 0x80151690 (12
 * tracks x 3 classes x 5 entries) with -1, then clears the 260-byte name table
 * at 0x80151968 and the 40 bytes at 0x80151A78.
 *
 * ROM: 0x800C9480 (168 bytes)
 */
#include "pp_rt.h"

void pp_records_reset(void);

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

/*
 * records_tables_clear — zeroes the global records tables.
 *
 * Clears five RAM tables with memset: 1152 bytes at 0x80150F88 (the per-track
 * best times, 12 x 96), 256 bytes at 0x80151410, 96 bytes at 0x80151578, 24 bytes
 * at 0x801515F8 and 112 bytes at 0x80151618.
 *
 * ROM: 0x800C9404 (124 bytes)
 */
#include "pp_rt.h"

void pp_records_tables_clear(void);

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

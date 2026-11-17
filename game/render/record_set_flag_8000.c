/*
 * record_set_flag_8000 — sets bit 15 of the halfword at offset 2 of a record.
 *
 * Takes the record address; ORs 0x8000 into the u16 at record+2 and leaves
 * everything else alone. No return value.
 *
 * ROM: 0x8008C874 (16 bytes)
 */
#include "pp_rt.h"

void pp_record_set_flag_8000(u32 arg0);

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

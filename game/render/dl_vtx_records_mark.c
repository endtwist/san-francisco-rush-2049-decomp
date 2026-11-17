/*
 * dl_vtx_records_mark — marks the 16-byte vertex records of a vertex block.
 *
 * Starting at the block address (forced into the 0x80000000 range), sets bit
 * 0x4000 in the u16 at record+6 of each record that does not have it yet and,
 * when arg1 is nonzero and the low 9 bits of that field are nonzero, replaces the
 * s16 at +8 with (low 9 bits << 5) minus its old value. Records are visited
 * until one has bit 0x8000 clear in the field at +6.
 *
 * ROM: 0x800966D8 (92 bytes)
 */
#include "pp_rt.h"

void pp_dl_vtx_records_mark(s32 arg0, s32 arg1);

void pp_dl_vtx_records_mark(s32 arg0, s32 arg1)
{
    {
        s32 temp_a0_2;
        s16 new_var;
        s32 new_var2;
        s32 var_v0;
        s32 temp_a0;
        s32 keep;
        var_v0 = (s32)((u32)arg0 | 2147483648u);
        new_var2 = 6;
loop_1:
        temp_a0 = pp_ld_u16((u32)var_v0 + 6 * 1u);
        keep = temp_a0;
        if (arg1)
            {
            }
        if (!(pp_ld_u16((u32)var_v0 + 6 * 1u) & 16384))
            {
                pp_st_u16((u32)var_v0 + 6 * 1u, (u16)(pp_ld_u16((u32)var_v0 + 6 * 1u) | 16384));
                if (arg1 != 0)
                    {
                        temp_a0_2 = temp_a0 & 511;
                        if (temp_a0_2 != 0)
                            {
                                pp_st_s16((u32)var_v0 + 8 * 1u, (s16)(((temp_a0_2 << 5) - (new_var = pp_ld_s16((u32)var_v0 + 8 * 1u))) & 65535));
                            }
                    }
            }
        if (keep & 32768)
            {
                var_v0 = var_v0 + 16;
                goto loop_1;
            }
    }
}

PPRet pp_thunk_dl_vtx_records_mark(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_dl_vtx_records_mark((s32)a[0].v.i, (s32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_dl_vtx_records_mark = { "dl_vtx_records_mark", 0x800966D8u, "ii", 'v', 32, pp_thunk_dl_vtx_records_mark, 'g' };

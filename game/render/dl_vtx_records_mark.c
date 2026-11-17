/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : dl_vtx_records_mark
 *   ROM addr : 0x800966D8   size: 92 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800966D8.c (byte-matched; lock src/blob/func_800966D8.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/render/dl_vtx_records_mark.c (see docs/058). */
#include "pp_rt.h"

void pp_dl_vtx_records_mark(s32 arg0, s32 arg1);

/* dl_vtx_records_mark @ 0x800966D8: mechanically ported by port.py */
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

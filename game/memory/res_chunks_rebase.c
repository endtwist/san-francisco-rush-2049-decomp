/*
 * res_chunks_rebase — re-points a parsed chunk table by an address delta.
 *
 * Takes the table, an address a and a delta d. It stores a + d as the table's
 * header pointer, adds d to the header's entry word, reloads the table's entry
 * pointer and count from the header, and adds d to every entry's offset word
 * (+4). res_slot_fixup calls it when a movable resource has been moved. A null
 * table is ignored.
 *
 * ROM: 0x80096BBC (108 bytes)
 */
#include "pp_rt.h"

void pp_res_chunks_rebase(u32 arg0, s32 arg1, s32 arg2);

/* res_chunks_rebase @ 0x80096BBC */
void pp_res_chunks_rebase(u32 arg0, s32 arg1, s32 arg2)
{
    {
        u32 temp_v0;
        u32 temp_v1;
        s32 temp_t2;
        s32 temp_t9;
        s32 var_a3;
        s32 var_v1;
        u32 temp_v0_2;
        temp_v0 = (u32)(arg1 + arg2);
        if (arg0 != 0)
            {
                temp_v0_2 = (u32)(pp_ld_s32(arg0 + 8 * 1u) + var_v1);
                pp_st_u32(arg0 + 0 * 1u, temp_v0);
                var_a3 = 0;
                pp_st_s32(temp_v0, pp_ld_s32(temp_v0) + arg2);
                temp_v1 = pp_ld_u32(arg0 + 0 * 1u);
                pp_st_s32(arg0 + 8 * 1u, pp_ld_s32(temp_v1 + 0 * 1u));
                pp_st_s32(arg0 + 4 * 1u, pp_ld_s32(temp_v1 + 4 * 1u));
                if (pp_ld_s32(arg0 + 4 * 1u) > 0)
                    {
                        var_v1 = 0;
                        do
                            {
                                var_a3 = var_a3 + 1;
                                temp_v0_2 = (u32)(pp_ld_s32(arg0 + 8 * 1u) + var_v1);
                                var_v1 = var_v1 + 12;
                                pp_st_s32(temp_v0_2 + 4 * 1u, pp_ld_s32(temp_v0_2 + 4 * 1u) + arg2);
                            }
                        while (var_a3 < pp_ld_s32(arg0 + 4 * 1u));
                    }
            }
    }
}

PPRet pp_thunk_res_chunks_rebase(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_res_chunks_rebase(a[0].v.i, (s32)a[1].v.i, (s32)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_res_chunks_rebase = { "res_chunks_rebase", 0x80096BBCu, "iii", 'v', 32, pp_thunk_res_chunks_rebase, 'g' };

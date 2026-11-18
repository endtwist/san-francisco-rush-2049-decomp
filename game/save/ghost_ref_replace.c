/*
 * ghost_ref_replace — replaces one id in the ghost lists.
 *
 * Searches the list at 0x8012E6E0 for the entry whose id (entry +8) equals
 * arg0 and overwrites that id with arg1. If it is not there, does the same
 * on the list at 0x80152028 (id at entry +4). Only the first match is
 * changed. Lists are linked through the first word of each entry.
 *
 * ROM: 0x800949D4 (112 bytes)
 */
#include "pp_rt.h"
#include "state.h"

void pp_ghost_ref_replace(s32 arg0, s32 arg1);

void pp_ghost_ref_replace(s32 arg0, s32 arg1)
{
    {
        u32 temp_v1;
        u32 var_v0;
        s32 var_v0_2;
        u32 temp_v1_2;
        var_v0 = LD(arr_8012E690, 6, z);
        if (var_v0 != 0)
            {
loop_1:
                temp_v1 = pp_ld_u32(var_v0 + 0 /*D_8012E6E0_Node.next*/);
                if (arg0 == pp_ld_s32(temp_v1 + 8 * 1u))
                    {
                        pp_st_s32(temp_v1 + 8 * 1u, arg1);
                        return;
                    }
                var_v0 = pp_ld_u32(temp_v1 + 0 /*D_8012E6E0_Node.next*/);
                if (var_v0 == 0)
                    {
                        goto block_4;
                    }
                goto loop_1;
            }
block_4:
        var_v0_2 = pp_ld_s32(0x80152028u);
        if (var_v0_2 != 0)
            {
loop_5:
                temp_v1_2 = pp_ld_u32((u32)var_v0_2 + 0 * 1u);
                if (arg0 == pp_ld_s32(temp_v1_2 + 4 * 1u))
                    {
                        pp_st_s32(temp_v1_2 + 4 * 1u, arg1);
                        return;
                    }
                var_v0_2 = pp_ld_s32(temp_v1_2 + 0 * 1u);
                if (var_v0_2 == 0)
                    {
                    }
                else
                    {
                        goto loop_5;
                    }
            }
    }
}

PPRet pp_thunk_ghost_ref_replace(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_ghost_ref_replace((s32)a[0].v.i, (s32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_ghost_ref_replace = { "ghost_ref_replace", 0x800949D4u, "ii", 'v', 32, pp_thunk_ghost_ref_replace, 'g' };

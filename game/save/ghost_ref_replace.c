/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : ghost_ref_replace
 *   ROM addr : 0x800949D4   size: 112 bytes   image: game (0x80086A50)
 *   subsystem: audio
 *   source   : SFRush2049-decomp/src/blob/func_800949D4.c (byte-matched; lock src/blob/func_800949D4.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/save/ghost_ref_replace.c (see docs/058). */
#include "pp_rt.h"

void pp_ghost_ref_replace(s32 arg0, s32 arg1);

/* ghost_ref_replace @ 0x800949D4: mechanically ported by port.py */
void pp_ghost_ref_replace(s32 arg0, s32 arg1)
{
    {
        u32 temp_v1;
        u32 var_v0;
        s32 var_v0_2;
        u32 temp_v1_2;
        var_v0 = pp_ld_u32(0x8012E6E0u);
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

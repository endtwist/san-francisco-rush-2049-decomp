/* wave-2 ui (docs/040 A.2/B.4 behavioural identity; gamecore/wave2/ui/STATUS.md)
 *   function : func_800A1BB4
 *   ROM addr : 0x800A1BB4   size: 184 bytes   image: game
 *   source   : SFRush2049-decomp/cloud/work/frontier/w10f/func_800A1BB4/best.c : func_800A1BB4 (attempt, slice)
 *   oracle   : PASS 1/1 differentials on gamecore/wave2/ui/test/cases.txt
 * Written by tools/port2/ui/choose.py from a tools/port/port.py transform (or a
 * hand override in gamecore/wave2/ui/overrides/). Do not edit: fix the override. */
#include "pp_rt.h"

void pp_func_800A1BB4(s32 index);

/* func_800A1BB4 @ 0x800A1BB4: mechanically ported by port.py */
void pp_func_800A1BB4(s32 index)
{
    {
        u32 data;
        u32 p;
        u32 next;
        if ((((s32)(pp_ld_s8(((0x80144030u + (u32)(index) * 772u) + 11 /*Rec.active*/)))) != 0))
            {
                (p = (u32)(pp_ld_u32(((0x80144D68u + (u32)(index) * 16u) + 0 /*ModelList.head*/))));
                while ((p != ((u32)(0))))
                    {
                        (data = (u32)(pp_ld_u32((p + 0 /*ModelLink.data*/))));
                        (next = (u32)(pp_ld_u32((data + 0 /*ModelData.next*/))));
                        if ((pp_ld_s32((data + 72 /*ModelData.enabled*/)) != 0))
                            {
                                if ((((s32)(pp_ld_s8(((((0x80144030u + (u32)(index) * 772u) + 128 /*Rec.sub*/) + (u32)(pp_ld_u8((data + 17 /*ModelData.wheel*/))) * 40u) + 5 /*Sub.on*/)))) != 0))
                                    break;
                            }
                        (p = (u32)(next));
                    }
                if ((p == ((u32)(0))))
                    pp_st_s8(((0x80144030u + (u32)(index) * 772u) + 11 /*Rec.active*/), ((s8)(0)));
            }
    }
}

PPRet pp_thunk_func_800A1BB4(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800A1BB4((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_800A1BB4 = { "func_800A1BB4", 0x800A1BB4u, "i", 'v', 32, pp_thunk_func_800A1BB4, 'g' };

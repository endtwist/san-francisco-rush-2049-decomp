/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_80108DA8
 *   ROM addr : 0x80108DA8   size: 408 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_80108DA8.c (byte-matched; lock src/blob/func_80108DA8.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_80108DA8.c (see docs/058). */
#include "pp_rt.h"

s32 pp_func_80108DA8(u32 node);

/* func_80108DA8 @ 0x80108DA8: mechanically ported by port.py */
s32 pp_func_80108DA8(u32 node)
{
    {
        s32 index;
        s32 hidden;
        (index = (s32)(pp_ld_s32((node + 44 /*MenuNode.index*/))));
        if ((((index >= ((s32)(pp_ld_s16(0x80151AD0u)))) || ((pp_ld_s32(0x801174B4u) & 8))) || (((s32)(pp_ld_s16(0x801543CAu))) < 2)))
            {
                pp_st_s32((node + 40 /*MenuNode.word28*/), 0);
                if ((((s32)(pp_ld_s8((node + 26 /*MenuNode.hidden*/)))) != 1))
                    {
                        pp_st_s8((node + 26 /*MenuNode.hidden*/), ((s8)(1)));
                        pp_call_v(0x80094EC8u, "i", "Input_ApplyPadConfig", 1, pp_ai((u32)(((u32)(node)))));
                    }
                return ((s32)(pp_ld_s8((node + 26 /*MenuNode.hidden*/))));
            }
        (hidden = (s32)((((s32)(pp_ld_s8(0x80156CE8u))) == 0)));
        if ((hidden == 0))
            {
                (hidden = (s32)((((s32)(pp_ld_s8(((0x801528F0u + (u32)(index) * 952u) + 23 /*.state*/)))) == 1)));
            }
        if ((hidden != ((s32)(pp_ld_s8((node + 26 /*MenuNode.hidden*/))))))
            {
                pp_st_s8((node + 26 /*MenuNode.hidden*/), ((s8)(hidden)));
                pp_call_v(0x80094EC8u, "i", "Input_ApplyPadConfig", 1, pp_ai((u32)(((u32)(node)))));
            }
        if ((((s32)(pp_ld_s8((node + 26 /*MenuNode.hidden*/)))) != 0))
            {
                return 1;
            }
        pp_st_s16((node + 14 /*MenuNode.x*/), ((s16)(pp_ld_s32((((0x80116028u + (u32)((((s32)(pp_ld_s16(0x80151AD0u))) - 1)) * 32u) + (u32)(index) * 8u) + 0 /*.x*/)))));
        pp_st_s16((node + 16 /*MenuNode.y*/), ((s16)(pp_ld_s32((((0x80116028u + (u32)((((s32)(pp_ld_s16(0x80151AD0u))) - 1)) * 32u) + (u32)(index) * 8u) + 4 /*.y*/)))));
        if ((((s32)(pp_ld_s16(0x80151AD0u))) >= 2))
            {
                pp_call_v(0x800EF5B0u, "iii", "func_800EF5B0", 3, pp_ai((u32)(((u32)(node)))), pp_ai((u32)(0x80120E34u)), pp_ai((u32)(0)));
                pp_st_s8((node + 24 /*MenuNode.alpha*/), ((s8)(96)));
            }
        pp_call_v(0x80094EC8u, "i", "Input_ApplyPadConfig", 1, pp_ai((u32)(((u32)(node)))));
        pp_st_s32(0x8011617Cu, ((s32)(pp_ld_s16((node + 20 /*MenuNode.w*/)))));
        pp_st_s32(0x80116180u, ((s32)(pp_ld_s16((node + 22 /*MenuNode.h*/)))));
        return 1;
    }
}

PPRet pp_thunk_func_80108DA8(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_func_80108DA8((u32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_80108DA8 = { "func_80108DA8", 0x80108DA8u, "i", 'i', 32, pp_thunk_func_80108DA8, 'g' };

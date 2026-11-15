/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : Input_SetPadSecondaryFlag
 *   ROM addr : 0x80094D68   size: 72 bytes   image: game (0x80086A50)
 *   subsystem: input
 *   source   : SFRush2049-decomp/src/blob/Input_SetPadSecondaryFlag.c (byte-matched; lock src/blob/Input_SetPadSecondaryFlag.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/Input_SetPadSecondaryFlag.c (see docs/058). */
#include "pp_rt.h"

void pp_Input_SetPadSecondaryFlag(s32 arg0, s32 arg1);

/* Input_SetPadSecondaryFlag @ 0x80094D68: mechanically ported by port.py */
void pp_Input_SetPadSecondaryFlag(s32 arg0, s32 arg1)
{
    {
        u32 temp_v0;
        u32 temp_v0_2;
        if ((arg1 != 0))
            {
                (temp_v0 = (u32)(((0x80140BF0u) + (u32)(arg0) * 32u)));
                ({ u32 _t1 = (temp_v0 + 21 /*PadConfig_s.unk15*/); pp_st_u8(_t1, (u8)((s32)pp_ld_u8(_t1) | (s32)(4))); });
                return;
            }
        (temp_v0_2 = (u32)(((0x80140BF0u) + (u32)(arg0) * 32u)));
        ({ u32 _t2 = (temp_v0_2 + 21 /*PadConfig_s.unk15*/); pp_st_u8(_t2, (u8)((s32)pp_ld_u8(_t2) & (s32)(65531))); });
    }
}

PPRet pp_thunk_Input_SetPadSecondaryFlag(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_Input_SetPadSecondaryFlag((s32)a[0].v.i, (s32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_Input_SetPadSecondaryFlag = { "Input_SetPadSecondaryFlag", 0x80094D68u, "ii", 'v', 32, pp_thunk_Input_SetPadSecondaryFlag, 'g' };

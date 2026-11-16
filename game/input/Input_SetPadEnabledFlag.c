/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : Input_SetPadEnabledFlag
 *   ROM addr : 0x80094D20   size: 72 bytes   image: game (0x80086A50)
 *   subsystem: input
 *   source   : SFRush2049-decomp/src/blob/Input_SetPadEnabledFlag.c (byte-matched; lock src/blob/Input_SetPadEnabledFlag.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/Input_SetPadEnabledFlag.c (see docs/058). */
#include "pp_rt.h"

void pp_Input_SetPadEnabledFlag(s32 arg0, s32 arg1);

/* Input_SetPadEnabledFlag @ 0x80094D20: mechanically ported by port.py */
void pp_Input_SetPadEnabledFlag(s32 arg0, s32 arg1)
{
    {
        u32 temp_v0;
        u32 temp_v0_2;
        if ((arg1 != 0))
            {
                (temp_v0 = (u32)(((0x80140BF0u) + (u32)(arg0) * 32u)));
                ({ u32 _t1 = (temp_v0 + 21 /*PadConfig_s.unk15*/); pp_st_u8(_t1, (u8)((s32)pp_ld_u8(_t1) | (s32)(128))); });
                return;
            }
        (temp_v0_2 = (u32)(((0x80140BF0u) + (u32)(arg0) * 32u)));
        ({ u32 _t2 = (temp_v0_2 + 21 /*PadConfig_s.unk15*/); pp_st_u8(_t2, (u8)((s32)pp_ld_u8(_t2) & (s32)(65407))); });
    }
}

PPRet pp_thunk_Input_SetPadEnabledFlag(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_Input_SetPadEnabledFlag((s32)a[0].v.i, (s32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_Input_SetPadEnabledFlag = { "Input_SetPadEnabledFlag", 0x80094D20u, "ii", 'v', 32, pp_thunk_Input_SetPadEnabledFlag, 'g' };

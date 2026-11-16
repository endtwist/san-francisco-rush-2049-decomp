/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : Input_SetAnalogBounds
 *   ROM addr : 0x80094E00   size: 136 bytes   image: game (0x80086A50)
 *   subsystem: input
 *   source   : SFRush2049-decomp/src/blob/Input_SetAnalogBounds.c (byte-matched; lock src/blob/Input_SetAnalogBounds.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/Input_SetAnalogBounds.c (see docs/058). */
#include "pp_rt.h"

void pp_Input_SetAnalogBounds(s32 arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4);

/* Input_SetAnalogBounds @ 0x80094E00: mechanically ported by port.py */
void pp_Input_SetAnalogBounds(s32 arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4)
{
    {
        if ((arg1 < 0))
            {
                pp_st_s16((((0x80140BF0u) + (u32)(arg0) * 32u) + 24 /*PadConfig_s.unk18*/), ((s16)(0)));
            }
        else
            {
                pp_st_s16((((0x80140BF0u) + (u32)(arg0) * 32u) + 24 /*PadConfig_s.unk18*/), ((s16)(arg1)));
            }
        if ((arg3 < 0))
            {
                pp_st_s16((((0x80140BF0u) + (u32)(arg0) * 32u) + 26 /*PadConfig_s.unk1A*/), ((s16)(0)));
            }
        else
            {
                pp_st_s16((((0x80140BF0u) + (u32)(arg0) * 32u) + 26 /*PadConfig_s.unk1A*/), ((s16)(arg3)));
            }
        if ((arg2 < 0))
            {
                pp_st_s16((((0x80140BF0u) + (u32)(arg0) * 32u) + 28 /*PadConfig_s.unk1C*/), ((s16)((((s32)(pp_ld_s16((((0x80140BF0u) + (u32)(arg0) * 32u) + 18 /*PadConfig_s.unk12*/)))) - 1))));
            }
        else
            {
                pp_st_s16((((0x80140BF0u) + (u32)(arg0) * 32u) + 28 /*PadConfig_s.unk1C*/), ((s16)(arg2)));
            }
        if ((arg4 < 0))
            {
                pp_st_s16((((0x80140BF0u) + (u32)(arg0) * 32u) + 30 /*PadConfig_s.unk1E*/), ((s16)((((s32)(pp_ld_s16((((0x80140BF0u) + (u32)(arg0) * 32u) + 16 /*PadConfig_s.unk10*/)))) - 1))));
                return;
            }
        pp_st_s16((((0x80140BF0u) + (u32)(arg0) * 32u) + 30 /*PadConfig_s.unk1E*/), ((s16)(arg4)));
    }
}

PPRet pp_thunk_Input_SetAnalogBounds(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_Input_SetAnalogBounds((s32)a[0].v.i, (s32)a[1].v.i, (s32)a[2].v.i, (s32)a[3].v.i, (s32)a[4].v.i);
    return r;
}
const PPPortInfo pp_info_Input_SetAnalogBounds = { "Input_SetAnalogBounds", 0x80094E00u, "iiiii", 'v', 32, pp_thunk_Input_SetAnalogBounds, 'g' };

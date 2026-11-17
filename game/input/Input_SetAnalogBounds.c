/*
 * Input_SetAnalogBounds — sets the four rectangle bounds of a sprite slot.
 *
 * Slot arg0 of the sprite slot table (0x80140BF0): +0x18 = arg1, +0x1A = arg3, +0x1C = arg2, +0x1E = arg4. A negative
 * argument selects a default: 0 for arg1 and arg3, the slot width (+0x12 or +0x10) minus 1 for arg2 and arg4.
 *
 * ROM: 0x80094E00 (136 bytes)
 */
#include "pp_rt.h"

void pp_Input_SetAnalogBounds(s32 arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4);

void pp_Input_SetAnalogBounds(s32 arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4)
{
    {
        if (arg1 < 0)
            {
                pp_st_s16(0x80140BF0u + (u32)arg0 * 32u + 24 /*PadConfig_s.unk18*/, 0);
            }
        else
            {
                pp_st_s16(0x80140BF0u + (u32)arg0 * 32u + 24 /*PadConfig_s.unk18*/, (s16)arg1);
            }
        if (arg3 < 0)
            {
                pp_st_s16(0x80140BF0u + (u32)arg0 * 32u + 26 /*PadConfig_s.unk1A*/, 0);
            }
        else
            {
                pp_st_s16(0x80140BF0u + (u32)arg0 * 32u + 26 /*PadConfig_s.unk1A*/, (s16)arg3);
            }
        if (arg2 < 0)
            {
                pp_st_s16(0x80140BF0u + (u32)arg0 * 32u + 28 /*PadConfig_s.unk1C*/, (s16)(pp_ld_s16(0x80140BF0u + (u32)arg0 * 32u + 18 /*PadConfig_s.unk12*/) - 1));
            }
        else
            {
                pp_st_s16(0x80140BF0u + (u32)arg0 * 32u + 28 /*PadConfig_s.unk1C*/, (s16)arg2);
            }
        if (arg4 < 0)
            {
                pp_st_s16(0x80140BF0u + (u32)arg0 * 32u + 30 /*PadConfig_s.unk1E*/, (s16)(pp_ld_s16(0x80140BF0u + (u32)arg0 * 32u + 16 /*PadConfig_s.unk10*/) - 1));
                return;
            }
        pp_st_s16(0x80140BF0u + (u32)arg0 * 32u + 30 /*PadConfig_s.unk1E*/, (s16)arg4);
    }
}

PPRet pp_thunk_Input_SetAnalogBounds(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_Input_SetAnalogBounds((s32)a[0].v.i, (s32)a[1].v.i, (s32)a[2].v.i, (s32)a[3].v.i, (s32)a[4].v.i);
    return r;
}
const PPPortInfo pp_info_Input_SetAnalogBounds = { "Input_SetAnalogBounds", 0x80094E00u, "iiiii", 'v', 32, pp_thunk_Input_SetAnalogBounds, 'g' };

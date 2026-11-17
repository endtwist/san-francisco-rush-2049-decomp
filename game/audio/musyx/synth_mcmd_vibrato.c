/*
 * synth_mcmd_vibrato — SoundMacro command 0x1C (VIBRATO): sets up the
 * voice's vibrato.
 *
 * Flag 0x8000 (scale by the modulation wheel) is set from the command, and
 * the period (in milliseconds or ticks) is stored at offset 0x70; a period
 * of 0 clears flag 0x4000 and switches vibrato off, otherwise it sets it.
 * The key and cent ranges from the command are normalised into offsets 0x78
 * and 0x79 and the starting phase (offset 0x6C) is 0 or half a period
 * depending on their signs.
 *
 * ROM: 0x80022A98 (448 bytes)
 */
#include "pp_rt.h"

u8 pp_synth_mcmd_vibrato(u32 state, u32 command);

u8 pp_synth_mcmd_vibrato(u32 state, u32 command)
{
    PP_FRAME(_fp, 8);
    {
        s8 keyRange;
        s8 centRange;
        if ((u8)(pp_ld_u32(command + 0 /*MacroCommand.word*/ + 0 * 4u) >> 24) & 3)
            {
                pp_st_u32(state + 36 /*MacroState.flags24*/, pp_ld_u32(state + 36 /*MacroState.flags24*/) | 32768);
            }
        else
            {
                pp_st_u32(state + 36 /*MacroState.flags24*/, pp_ld_u32(state + 36 /*MacroState.flags24*/) & (u32)~32768);
            }
        pp_st_u32(_fp + 0, (u16)(pp_ld_u32(command + 0 /*MacroCommand.word*/ + 1 * 4u) >> 16));
        if ((u8)(pp_ld_u32(command + 0 /*MacroCommand.word*/ + 1 * 4u) >> 8) & 1)
            {
                pp_call_v(0x8001E930u, "i", "sndConvertMs", 1, pp_ai(_fp + 0));
            }
        else
            {
                pp_call_v(0x8001E940u, "ii", "sndConvertTicks", 2, pp_ai(_fp + 0), pp_ai(state));
            }
        if (pp_ld_u32(_fp + 0))
            {
                pp_st_u32(state + 36 /*MacroState.flags24*/, pp_ld_u32(state + 36 /*MacroState.flags24*/) | 16384);
                pp_st_u32(state + 112 /*MacroState.period70*/, pp_ld_u32(_fp + 0));
                keyRange = (s8)(pp_ld_u32(command + 0 /*MacroCommand.word*/ + 0 * 4u) >> 8);
                centRange = (s8)(pp_ld_u32(command + 0 /*MacroCommand.word*/ + 0 * 4u) >> 16);
                if (keyRange < 0)
                    {
                        if (centRange < 0)
                            pp_st_u8(state + 121 /*MacroState.centRange79*/, (u8)-centRange);
                        else
                            pp_st_u8(state + 121 /*MacroState.centRange79*/, (u8)centRange);
                        pp_st_u8(state + 120 /*MacroState.keyRange78*/, (u8)-keyRange);
                        pp_st_u32(state + 108 /*MacroState.currentTime6C*/, pp_div_u32(pp_ld_u32(state + 112 /*MacroState.period70*/), 2));
                    }
                else
                    {
                        if (centRange < 0)
                            {
                                if (keyRange == 0)
                                    {
                                        pp_st_u8(state + 121 /*MacroState.centRange79*/, (u8)-centRange);
                                        pp_st_u32(state + 108 /*MacroState.currentTime6C*/, pp_div_u32(pp_ld_u32(state + 112 /*MacroState.period70*/), 2));
                                    }
                                else
                                    {
                                        --keyRange;
                                        pp_st_u8(state + 121 /*MacroState.centRange79*/, (u8)(100 - centRange));
                                        pp_st_u32(state + 108 /*MacroState.currentTime6C*/, 0);
                                    }
                            }
                        else
                            {
                                pp_st_u8(state + 121 /*MacroState.centRange79*/, (u8)centRange);
                                pp_st_u32(state + 108 /*MacroState.currentTime6C*/, 0);
                            }
                        pp_st_u8(state + 120 /*MacroState.keyRange78*/, (u8)keyRange);
                    }
            }
        else
            {
                pp_st_u32(state + 36 /*MacroState.flags24*/, pp_ld_u32(state + 36 /*MacroState.flags24*/) & (u32)~16384);
            }
        return 0;
    }
}

PPRet pp_thunk_synth_mcmd_vibrato(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_synth_mcmd_vibrato(a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_synth_mcmd_vibrato = { "synth_mcmd_vibrato", 0x80022A98u, "ii", 'i', 8, pp_thunk_synth_mcmd_vibrato, 'g' };

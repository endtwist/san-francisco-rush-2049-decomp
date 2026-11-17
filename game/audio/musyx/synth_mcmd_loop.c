/*
 * synth_mcmd_loop — SoundMacro command 0x05 (LOOP): jumps back to a step a
 * counted number of times.
 *
 * The loop counter (offset 0x68) is loaded on entry with the repeat count, a
 * random value below it, or 0xFFFF for an endless loop. Each pass decrements
 * it and jumps back to the given step. A loop can also end early on key-off
 * or when the hardware voice has finished, depending on the command's flags.
 *
 * ROM: 0x80021F84 (476 bytes)
 */
#include "pp_rt.h"

u8 pp_synth_mcmd_loop(u32 state, u32 command);

u8 pp_synth_mcmd_loop(u32 state, u32 command)
{
    {
        if (pp_ld_u16(state + 104 /*MacroState.loop68*/) == 0)
            {
                if ((u8)(pp_ld_u32(command + 0 /*MacroCommand.word*/ + 0 * 4u) >> 16) & 1)
                    {
                        pp_st_u16(state + 104 /*MacroState.loop68*/, (u16)pp_rem_s32((u16)pp_call_i(0x8001E790u, "", "sndRand", 0), (u16)(pp_ld_u32(command + 0 /*MacroCommand.word*/ + 1 * 4u) >> 16)));
                    }
                else
                    {
                        pp_st_u16(state + 104 /*MacroState.loop68*/, (u16)(pp_ld_u32(command + 0 /*MacroCommand.word*/ + 1 * 4u) >> 16));
                    }
                if (pp_ld_u16(state + 104 /*MacroState.loop68*/) == 65535)
                    goto skip;
                pp_st_u16(state + 104 /*MacroState.loop68*/, (u16)(pp_ld_u16(state + 104 /*MacroState.loop68*/) + 1));
            }
        else
            if (pp_ld_u16(state + 104 /*MacroState.loop68*/) == 65535)
                {
                    goto skip;
                }
        if (({ u32 _t2 = state + 104 /*MacroState.loop68*/; u16 _o = pp_ld_u16(_t2); u16 _n = (u16)(_o - 1); pp_st_u16(_t2, _n); _n; }) != 0)
            {
skip:
                if (((u8)(pp_ld_u32(command + 0 /*MacroCommand.word*/ + 0 * 4u) >> 8) & 1) != 0 && !(pp_ld_u32(state + 36 /*MacroState.flags24*/) & 1073741824u) && (pp_ld_u32(state + 36 /*MacroState.flags24*/) & 8))
                    {
                        pp_st_u16(state + 104 /*MacroState.loop68*/, 0);
                    }
                else
                    if (((u8)(pp_ld_u32(command + 0 /*MacroCommand.word*/ + 0 * 4u) >> 24) & 1) && !(pp_ld_u32(state + 36 /*MacroState.flags24*/) & 32) && !(u8)pp_call_i(0x8001467Cu, "i", "hwIsActive", 1, pp_ai(pp_ld_u32(state + 96 /*MacroState.identifier60*/) & 255)))
                        {
                            pp_st_u16(state + 104 /*MacroState.loop68*/, 0);
                        }
                    else
                        {
                            pp_st_u32(state + 4 /*MacroState.current04*/, pp_ld_u32(state + 0 /*MacroState.start00*/) + (u32)(s32)(u16)pp_ld_u32(command + 0 /*MacroCommand.word*/ + 1 * 4u) * 8u);
                        }
            }
        return 0;
    }
}

PPRet pp_thunk_synth_mcmd_loop(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_synth_mcmd_loop(a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_synth_mcmd_loop = { "synth_mcmd_loop", 0x80021F84u, "ii", 'i', 8, pp_thunk_synth_mcmd_loop, 'g' };

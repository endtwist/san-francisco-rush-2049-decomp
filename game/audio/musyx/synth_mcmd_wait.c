/*
 * synth_mcmd_wait — SoundMacro command 0x04 (WAIT): delays the voice.
 *
 * The time is in ticks or, if the command says so, milliseconds; an option
 * picks a random wait below it, and 0xFFFF waits forever. Options can end
 * the wait early: on key-off (returns at once if the voice is already keyed
 * off, otherwise sets flag 4) or when the sample has ended (returns at once
 * if the hardware voice is idle, otherwise sets flag 0x100000). Sets the
 * voice's deadline (offset 0x9C) from its clock (offset 0xA4) or its tick
 * base (offset 0xA0); a deadline that has already passed is not waited for.
 * Returns 1 if the voice must now wait, which ends its time slice.
 *
 * ROM: 0x8002193C (608 bytes)
 */
#include "pp_rt.h"

u8 pp_synth_mcmd_wait(u32 state, u32 command);

u8 pp_synth_mcmd_wait(u32 state, u32 command)
{
    PP_FRAME(_fp, 8);
    {
        u8 milliseconds;
        u8 result;
        result = 0;
        pp_st_u32(_fp + 0, (u16)(pp_ld_u32(command + 0 /*MacroCommand.word*/ + 1 * 4u) >> 16));
        if (pp_ld_u32(_fp + 0) != 0)
            {
                if ((u8)(pp_ld_u32(command + 0 /*MacroCommand.word*/ + 0 * 4u) >> 8) & 1)
                    {
                        if (pp_ld_u32(state + 36 /*MacroState.flags24*/) & 8)
                            return 0;
                        pp_st_u32(state + 36 /*MacroState.flags24*/, pp_ld_u32(state + 36 /*MacroState.flags24*/) | 4);
                    }
                else
                    {
                        pp_st_u32(state + 36 /*MacroState.flags24*/, pp_ld_u32(state + 36 /*MacroState.flags24*/) & ~4u);
                    }
                if ((u8)(pp_ld_u32(command + 0 /*MacroCommand.word*/ + 0 * 4u) >> 24) & 1)
                    {
                        if (!(pp_ld_u32(state + 36 /*MacroState.flags24*/) & 32) && !(u8)pp_call_i(0x8001467Cu, "i", "hwIsActive", 1, pp_ai(pp_ld_u32(state + 96 /*MacroState.identifier60*/) & 255)))
                            return 0;
                        pp_st_u32(state + 36 /*MacroState.flags24*/, pp_ld_u32(state + 36 /*MacroState.flags24*/) | 1048576);
                    }
                else
                    {
                        pp_st_u32(state + 36 /*MacroState.flags24*/, pp_ld_u32(state + 36 /*MacroState.flags24*/) & ~1048576u);
                    }
                if ((u8)(pp_ld_u32(command + 0 /*MacroCommand.word*/ + 0 * 4u) >> 16) & 1)
                    pp_st_u32(_fp + 0, pp_rem_u32((u16)pp_call_i(0x8001E790u, "", "sndRand", 0), pp_ld_u32(_fp + 0)));
                if (pp_ld_u32(_fp + 0) != 65535)
                    {
                        milliseconds = (u8)((u8)(pp_ld_u32(command + 0 /*MacroCommand.word*/ + 1 * 4u) >> 8) & 1);
                        if (milliseconds)
                            pp_call_v(0x8001E930u, "i", "sndConvertMs", 1, pp_ai(_fp + 0));
                        else
                            pp_call_v(0x8001E940u, "ii", "sndConvertTicks", 2, pp_ai(_fp + 0), pp_ai(state));
                        if (milliseconds)
                            {
                                pp_st_u32(state + 156 /*MacroState.deadline9C*/, pp_ld_u32(state + 164 /*MacroState.clockA4*/) + pp_ld_u32(_fp + 0));
                            }
                        else
                            {
                                pp_st_u32(state + 156 /*MacroState.deadline9C*/, pp_ld_u32(state + 160 /*MacroState.baseA0*/) + pp_ld_u32(_fp + 0));
                                if (pp_ld_u32(state + 156 /*MacroState.deadline9C*/) <= pp_ld_u32(state + 164 /*MacroState.clockA4*/))
                                    {
                                        pp_st_u32(state + 160 /*MacroState.baseA0*/, pp_ld_u32(state + 156 /*MacroState.deadline9C*/));
                                        pp_st_u32(state + 156 /*MacroState.deadline9C*/, 0);
                                    }
                            }
                    }
                else
                    {
                        pp_st_u32(state + 156 /*MacroState.deadline9C*/, 4294967295u);
                    }
                result = (u8)(pp_ld_u32(state + 156 /*MacroState.deadline9C*/) != 0);
            }
        return result;
    }
}

PPRet pp_thunk_synth_mcmd_wait(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_synth_mcmd_wait(a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_synth_mcmd_wait = { "synth_mcmd_wait", 0x8002193Cu, "ii", 'i', 8, pp_thunk_synth_mcmd_wait, 'g' };

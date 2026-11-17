/*
 * synth_mcmd_trap_event — SoundMacro command 0x28 (TRAP_EVENT): stores a
 * trap target (macro and step, offsets 0x1C and 0x20) that macHandle() jumps
 * to once the voice is keyed off. Does nothing if the macro does not exist.
 *
 * ROM: 0x80021F08 (96 bytes)
 */
#include "pp_rt.h"

u8 pp_synth_mcmd_trap_event(u32 state, u32 command);

u8 pp_synth_mcmd_trap_event(u32 state, u32 command)
{
    {
        u32 start;
        start = pp_call_i(0x80016C20u, "i", "dataGetMacro", 1, pp_ai((u16)((pp_ld_u32(command + 0 /*MacroCommand.word*/ + 0 * 4u) >> 16) & 65535)));
        if (start != 0)
            {
                pp_st_u32(state + 28 /*MacroState.field1C*/, start);
                pp_st_u32(state + 32 /*MacroState.field20*/, start + (pp_ld_u32(command + 0 /*MacroCommand.word*/ + 1 * 4u) & 65535) * 8u);
            }
        return 0;
    }
}

PPRet pp_thunk_synth_mcmd_trap_event(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_synth_mcmd_trap_event(a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_synth_mcmd_trap_event = { "synth_mcmd_trap_event", 0x80021F08u, "ii", 'i', 8, pp_thunk_synth_mcmd_trap_event, 'g' };

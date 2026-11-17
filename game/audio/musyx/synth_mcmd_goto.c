/*
 * synth_mcmd_goto — SoundMacro command 0x06 (GOTO): jumps to a step of
 * another macro.
 *
 * Saves the current macro and position (offsets 8 and 0xC) so a later STOP
 * can return, then continues at the given step of the macro with the given
 * id. If that macro does not exist the voice ends.
 *
 * ROM: 0x80021E74 (148 bytes)
 */
#include "pp_rt.h"

u8 pp_synth_mcmd_goto(u32 state, u32 command);

u8 pp_synth_mcmd_goto(u32 state, u32 command)
{
    {
        u32 address;
        if ((address = pp_call_i(0x80016C20u, "i", "dataGetMacro", 1, pp_ai((u16)(pp_ld_u32(command + 0 /*MacroCommand.word*/ + 0 * 4u) >> 16)))) != 0)
            {
                pp_st_u32(state + 8 /*MacroState.field08*/, pp_ld_u32(state + 0 /*MacroState.field00*/));
                pp_st_u32(state + 12 /*MacroState.field0C*/, pp_ld_u32(state + 4 /*MacroState.field04*/));
                pp_st_u32(state + 0 /*MacroState.field00*/, address);
                pp_st_u32(state + 4 /*MacroState.field04*/, address + (pp_ld_u32(command + 0 /*MacroCommand.word*/ + 1 * 4u) & 65535) * 8u);
                return 0;
            }
        return (u8)pp_call_i(0x80021BC0u, "ii", "synth_mcmd_end", 2, pp_ai(state), pp_ai(command));
    }
}

PPRet pp_thunk_synth_mcmd_goto(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_synth_mcmd_goto(a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_synth_mcmd_goto = { "synth_mcmd_goto", 0x80021E74u, "ii", 'i', 8, pp_thunk_synth_mcmd_goto, 'g' };

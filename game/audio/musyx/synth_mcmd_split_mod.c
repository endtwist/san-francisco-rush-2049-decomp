/*
 * synth_mcmd_split_mod — SoundMacro command 0x0A (SPLITMOD): if the voice
 * has a MIDI channel and its modulation wheel (top 7 bits) is at least the
 * given value, continues at a step of another macro.
 *
 * ROM: 0x80021D5C (156 bytes)
 */
#include "pp_rt.h"

u8 pp_synth_mcmd_split_mod(u32 state, u32 command);

u8 pp_synth_mcmd_split_mod(u32 state, u32 command)
{
    {
        u32 address;
        u8 modulation;
        if (pp_ld_u8(state + 74 /*MacroState.field4A*/) != 255)
            {
                modulation = (u8)((u16)pp_call_i(0x800214C8u, "i", "inpGetModulation", 1, pp_ai(state)) >> 7);
                if (modulation >= (u8)(pp_ld_u32(command + 0 /*MacroCommand.word*/ + 0 * 4u) >> 8))
                    {
                        if ((address = pp_call_i(0x80016C20u, "i", "dataGetMacro", 1, pp_ai((u16)(pp_ld_u32(command + 0 /*MacroCommand.word*/ + 0 * 4u) >> 16)))) != 0)
                            {
                                pp_st_u32(state + 0 /*MacroState.field00*/, address);
                                pp_st_u32(state + 4 /*MacroState.field04*/, address + (pp_ld_u32(command + 0 /*MacroCommand.word*/ + 1 * 4u) & 65535) * 8u);
                            }
                    }
            }
        return 0;
    }
}

PPRet pp_thunk_synth_mcmd_split_mod(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_synth_mcmd_split_mod(a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_synth_mcmd_split_mod = { "synth_mcmd_split_mod", 0x80021D5Cu, "ii", 'i', 8, pp_thunk_synth_mcmd_split_mod, 'g' };

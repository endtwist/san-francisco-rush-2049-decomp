/*
 * synth_mcmd_portamento — SoundMacro command 0x1B (PORTAMENTO): switches
 * note gliding on or off.
 *
 * Stores the mode (offset 0x98) and the glide time (offset 0x90, in
 * milliseconds or sequencer ticks depending on a command flag). Sub-command
 * 0 turns it off and clears the channel's portamento flag; sub-command 1
 * turns it on, first initialising the glide with synthInitPortamento() if it
 * was off.
 *
 * ROM: 0x800239A4 (304 bytes)
 */
#include "pp_rt.h"

u8 pp_synth_mcmd_portamento(u32 state, u32 command);

u8 pp_synth_mcmd_portamento(u32 state, u32 command)
{
    PP_FRAME(_fp, 8);
    {
        pp_st_u8(state + 152 /*MacroState.mode98*/, (u8)(pp_ld_u32(command + 0 /*MacroCommand.word*/ + 0 * 4u) >> 16));
        pp_st_u32(_fp + 0, (u16)(pp_ld_u32(command + 0 /*MacroCommand.word*/ + 1 * 4u) >> 16));
        if ((u8)(pp_ld_u32(command + 0 /*MacroCommand.word*/ + 1 * 4u) >> 8) & 1)
            {
                pp_call_v(0x8001E930u, "i", "sndConvertMs", 1, pp_ai(_fp + 0));
            }
        else
            {
                pp_call_v(0x8001E940u, "ii", "sndConvertTicks", 2, pp_ai(_fp + 0), pp_ai(state));
            }
        pp_st_u32(state + 144 /*MacroState.time90*/, pp_ld_u32(_fp + 0));
        switch ((s32)(u8)(pp_ld_u32(command + 0 /*MacroCommand.word*/ + 0 * 4u) >> 8))
            {
                case 0:
                    pp_st_u32(state + 36 /*MacroState.flags24*/, pp_ld_u32(state + 36 /*MacroState.flags24*/) & (u32)~2048);
                pp_st_u32(state + 36 /*MacroState.flags24*/, pp_ld_u32(state + 36 /*MacroState.flags24*/) | 4096);
                if (pp_ld_u8(state + 74 /*MacroState.channel4A*/) != 255)
                    pp_call_v(0x80020FDCu, "iii", "synth_porta_flag_set", 3, pp_ai(pp_ld_u8(state + 74 /*MacroState.channel4A*/)), pp_ai(pp_ld_u8(state + 75 /*MacroState.set4B*/)), pp_ai(0));
                break;
                case 1:
                    if (!(pp_ld_u32(state + 36 /*MacroState.flags24*/) & 2048))
                        pp_call_v(0x80019BE4u, "i", "synthInitPortamento", 1, pp_ai(state));
                pp_st_u32(state + 36 /*MacroState.flags24*/, pp_ld_u32(state + 36 /*MacroState.flags24*/) | 6144);
                break;
            }
        return 0;
    }
}

PPRet pp_thunk_synth_mcmd_portamento(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_synth_mcmd_portamento(a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_synth_mcmd_portamento = { "synth_mcmd_portamento", 0x800239A4u, "ii", 'i', 8, pp_thunk_synth_mcmd_portamento, 'g' };

/*
 * synth_input_select — MusyX synth: adds a controller source to a voice's
 * input definition.
 *
 * Used by the SoundMacro *_SELECT commands. `flag` is the bit in the voice's
 * flags that marks the input as customised: the first command after the flag
 * is clear (or any command with combine mode 0) empties the definition and
 * sets it. A source (translated controller number, combine mode, scale =
 * percent * 256 / 100) is then appended if fewer than 4 are present.
 *
 * ROM: 0x80023754 (196 bytes)
 */
#include "pp_rt.h"

void pp_synth_input_select(u32 state, u32 control, u32 command, u32 flag);

void pp_synth_input_select(u32 state, u32 control, u32 command, u32 flag)
{
    {
        u8 combination;
        u8 index;
        combination = (u8)pp_ld_u32(command + 0 /*MacroCommand.word*/ + 1 * 4u);
        if (!(pp_ld_u32(state + 36 /*MacroState.flags24*/) & flag) || combination == 0)
            {
                pp_st_u32(state + 36 /*MacroState.flags24*/, pp_ld_u32(state + 36 /*MacroState.flags24*/) | flag);
                pp_st_u8(control + 16 /*MacroControl.count*/, 0);
            }
        if (pp_ld_u8(control + 16 /*MacroControl.count*/) < 4)
            {
                index = ({ u32 _t2 = control + 16 /*MacroControl.count*/; u8 _o = pp_ld_u8(_t2); u8 _n = (u8)(_o + 1); pp_st_u8(_t2, _n); _o; });
                pp_st_u8(control + 0 /*MacroControl.entries*/ + index * 4u + 0 /*ControlEntry.controller*/, (u8)pp_call_i(0x80021548u, "i", "inpTranslateExCtrl", 1, pp_ai((u8)(pp_ld_u32(command + 0 /*MacroCommand.word*/ + 0 * 4u) >> 8))));
                pp_st_u8(control + 0 /*MacroControl.entries*/ + index * 4u + 1 /*ControlEntry.combination*/, combination);
                pp_st_s16(control + 0 /*MacroControl.entries*/ + index * 4u + 2 /*ControlEntry.scale*/, (s16)pp_div_s32((s16)(pp_ld_u32(command + 0 /*MacroCommand.word*/ + 0 * 4u) >> 16) * 256, 100));
            }
    }
}

PPRet pp_thunk_synth_input_select(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_synth_input_select(a[0].v.i, a[1].v.i, a[2].v.i, a[3].v.i);
    return r;
}
const PPPortInfo pp_info_synth_input_select = { "synth_input_select", 0x80023754u, "iiii", 'v', 32, pp_thunk_synth_input_select, 'g' };

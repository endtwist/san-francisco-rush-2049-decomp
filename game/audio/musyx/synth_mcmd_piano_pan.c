/*
 * synth_mcmd_piano_pan — SoundMacro command 0x0B (PIANOPAN): sets the pan
 * from the note: a centre value plus (note - reference key) * signed scale /
 * 128, clamped to the pan range 0 to 0x7F0000.
 *
 * ROM: 0x80023190 (140 bytes)
 */
#include "pp_rt.h"

u8 pp_synth_mcmd_piano_pan(u32 state, u32 command);

u8 pp_synth_mcmd_piano_pan(u32 state, u32 command)
{
    {
        u32 parameter;
        s32 value;
        u32 gain;
        s32 limited;
        parameter = pp_ld_u32(command + 0 /*MacroCommand.word*/ + 0 * 4u);
        value = (s32)(((u32)pp_ld_u16(state + 80 /*MacroState.field50*/) << 16) - (((parameter >> 16) & 255) << 16));
        gain = (parameter >> 8) & 255;
        gain = (u32)(s8)gain;
        value = (s32)((u32)value * gain);
        value = value >> 7;
        value = value + ((u8)(parameter >> 24) << 16);
        if (value < 0)
            {
                value = 0;
            }
        else
            {
                limited = value;
                if (value > 8323072)
                    limited = 8323072;
                value = limited;
            }
        pp_st_s32(state + 56 /*MacroState.field38*/, value);
        return 0;
    }
}

PPRet pp_thunk_synth_mcmd_piano_pan(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_synth_mcmd_piano_pan(a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_synth_mcmd_piano_pan = { "synth_mcmd_piano_pan", 0x80023190u, "ii", 'i', 8, pp_thunk_synth_mcmd_piano_pan, 'g' };

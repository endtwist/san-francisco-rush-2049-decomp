/*
 * synth_mcmd_if_compare — SoundMacro commands 0x70 and 0x71 (IF_EQUAL and
 * IF_LESS, selected by `comparison` 0 or 1): compares two variables or
 * immediates, optionally negating the result, and jumps to the given step
 * when it is true.
 *
 * ROM: 0x80023DB8 (228 bytes)
 */
#include "pp_rt.h"

u8 pp_synth_mcmd_if_compare(u32 voice, u32 command, u8 comparison);

u8 pp_synth_mcmd_if_compare(u32 voice, u32 command, u8 comparison)
{
    {
        s16 left;
        s16 right;
        u8 condition;
        left = (s16)pp_call_i(0x80023AD4u, "iii", "synth_var_get", 3, pp_ai(voice), pp_ai((u8)(pp_ld_u32(command + 0 /*MacroCommand.word0*/) >> 8)), pp_ai((u8)(pp_ld_u32(command + 0 /*MacroCommand.word0*/) >> 16)));
        right = (s16)pp_call_i(0x80023AD4u, "iii", "synth_var_get", 3, pp_ai(voice), pp_ai((u8)(pp_ld_u32(command + 0 /*MacroCommand.word0*/) >> 24)), pp_ai((u8)pp_ld_u32(command + 4 /*MacroCommand.word1*/)));
        switch ((s32)comparison)
            {
                case 0:
                    condition = (u8)(left == right);
                break;
                case 1:
                    condition = (u8)(left < right);
                break;
            }
        if ((pp_ld_u32(command + 4 /*MacroCommand.word1*/) >> 8) & 255)
            {
                condition = (u8)!condition;
            }
        if (condition)
            {
                pp_st_u32(voice + 4 /*VoiceState.current*/, pp_ld_u32(voice + 0 /*VoiceState.program*/) + ((pp_ld_u32(command + 4 /*MacroCommand.word1*/) >> 16) & 65535) * 8u);
            }
        return 0;
    }
}

PPRet pp_thunk_synth_mcmd_if_compare(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_synth_mcmd_if_compare(a[0].v.i, a[1].v.i, (u8)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_synth_mcmd_if_compare = { "synth_mcmd_if_compare", 0x80023DB8u, "iii", 'i', 8, pp_thunk_synth_mcmd_if_compare, 'g' };

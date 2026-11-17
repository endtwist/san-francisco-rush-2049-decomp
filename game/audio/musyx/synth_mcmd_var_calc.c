/*
 * synth_mcmd_var_calc — SoundMacro commands 0x60 to 0x64 (ADD_VARS,
 * SUB_VARS, MUL_VARS, DIV_VARS and ADDI_VARS, selected by `operation` 0 to
 * 4).
 *
 * Reads variable A and variable B (or, for ADDI, a 16-bit immediate),
 * applies the operation (a division by 0 gives 0) and stores the result,
 * clamped to 16 bits, in the destination variable.
 *
 * ROM: 0x80023BDC (404 bytes)
 */
#include "pp_rt.h"

u8 pp_synth_mcmd_var_calc(u32 voice, u32 command, u8 operation);

u8 pp_synth_mcmd_var_calc(u32 voice, u32 command, u8 operation)
{
    {
        s32 left;
        s32 right;
        s32 result;
        left = (s16)pp_call_i(0x80023AD4u, "iii", "synth_var_get", 3, pp_ai(voice), pp_ai((u8)((pp_ld_u32(command + 0 /*MacroCommand.word0*/) >> 24) & 255)), pp_ai((u8)(pp_ld_u32(command + 4 /*MacroCommand.word1*/) & 255)));
        if (operation == 4)
            {
                right = (s16)(pp_ld_u32(command + 4 /*MacroCommand.word1*/) >> 8);
            }
        else
            {
                right = (s16)pp_call_i(0x80023AD4u, "iii", "synth_var_get", 3, pp_ai(voice), pp_ai((u8)((pp_ld_u32(command + 4 /*MacroCommand.word1*/) >> 8) & 255)), pp_ai((u8)((pp_ld_u32(command + 4 /*MacroCommand.word1*/) >> 16) & 255)));
            }
        switch ((s32)operation)
            {
                case 4:
                    case 0:
                        result = left + right;
                break;
                case 1:
                    result = left - right;
                break;
                case 2:
                    result = left * right;
                break;
                case 3:
                    result = right != 0 ? pp_div_s32(left, right) : 0;
                break;
            }
        pp_call_v(0x80023B50u, "iiii", "synth_var_set", 4, pp_ai(voice), pp_ai((u8)((pp_ld_u32(command + 0 /*MacroCommand.word0*/) >> 8) & 255)), pp_ai((u8)((pp_ld_u32(command + 0 /*MacroCommand.word0*/) >> 16) & 255)), pp_ai((u32)(s16)(result < -32768 ? -32768 : (result > 32767 ? 32767 : result))));
        return 0;
    }
}

PPRet pp_thunk_synth_mcmd_var_calc(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_synth_mcmd_var_calc(a[0].v.i, a[1].v.i, (u8)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_synth_mcmd_var_calc = { "synth_mcmd_var_calc", 0x80023BDCu, "iii", 'i', 8, pp_thunk_synth_mcmd_var_calc, 'g' };

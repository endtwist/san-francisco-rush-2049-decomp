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
#include "rom_calls.h"
#include "native/types.h"
#include "native/nat.h"
s16 pp_synth_var_get(VoiceState *voice, u8 isController, u8 index);
void pp_synth_var_set(VoiceState *voice, u8 isController, u8 index, s16 value);

u8 pp_synth_mcmd_var_calc(VoiceState *voice, MacroCommand *command, u8 operation);

u8 pp_synth_mcmd_var_calc(VoiceState *voice, MacroCommand *command, u8 operation)
{
    {
        s32 left;
        s32 right;
        s32 result;
        left = (s16)pp_synth_var_get(voice, (u8)((command->word0 >> 24) & 255), (u8)(command->word1 & 255));
        if (operation == 4)
            {
                right = (s16)(command->word1 >> 8);
            }
        else
            {
                right = (s16)pp_synth_var_get(voice, (u8)((command->word1 >> 8) & 255), (u8)((command->word1 >> 16) & 255));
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
        pp_synth_var_set(voice, (u8)((command->word0 >> 8) & 255), (u8)((command->word0 >> 16) & 255), (s16)(result < -32768 ? -32768 : (result > 32767 ? 32767 : result)));
        return 0;
    }
}

PPRet pp_thunk_synth_mcmd_var_calc(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_synth_mcmd_var_calc((VoiceState *)nat_ptr(a[0].v.i), (MacroCommand *)nat_obj_at(NAT_SID_MacroCommand, a[1].v.i), (u8)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_synth_mcmd_var_calc = { "synth_mcmd_var_calc", 0x80023BDCu, "iii", 'i', 8, pp_thunk_synth_mcmd_var_calc, 'g' };

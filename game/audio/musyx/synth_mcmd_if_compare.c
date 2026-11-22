/*
 * synth_mcmd_if_compare — SoundMacro commands 0x70 and 0x71 (IF_EQUAL and
 * IF_LESS, selected by `comparison` 0 or 1): compares two variables or
 * immediates, optionally negating the result, and jumps to the given step
 * when it is true.
 *
 * ROM: 0x80023DB8 (228 bytes)
 */
#include "pp_rt.h"
#include "rom_calls.h"
#include "native/types.h"
#include "native/nat.h"
s16 pp_synth_var_get(VoiceState *voice, u8 isController, u8 index);

u8 pp_synth_mcmd_if_compare(VoiceState *voice, MacroCommand *command, u8 comparison);

u8 pp_synth_mcmd_if_compare(VoiceState *voice, MacroCommand *command, u8 comparison)
{
    {
        s16 left;
        s16 right;
        u8 condition;
        left = (s16)pp_synth_var_get(voice, (u8)(command->word0 >> 8), (u8)(command->word0 >> 16));
        right = (s16)pp_synth_var_get(voice, (u8)(command->word0 >> 24), (u8)command->word1);
        switch ((s32)comparison)
            {
                case 0:
                    condition = (u8)(left == right);
                break;
                case 1:
                    condition = (u8)(left < right);
                break;
            }
        if ((command->word1 >> 8) & 255)
            {
                condition = (u8)!condition;
            }
        if (condition)
            {
                (voice->current04 = voice->command00 + ((command->word1 >> 16) & 65535) * 8u);
            }
        return 0;
    }
}

PPRet pp_thunk_synth_mcmd_if_compare(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_synth_mcmd_if_compare((VoiceState *)nat_ptr(a[0].v.i), (MacroCommand *)nat_obj_at(NAT_SID_MacroCommand, a[1].v.i), (u8)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_synth_mcmd_if_compare = { "synth_mcmd_if_compare", 0x80023DB8u, "iii", 'i', 8, pp_thunk_synth_mcmd_if_compare, 'g' };

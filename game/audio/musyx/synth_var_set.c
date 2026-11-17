/*
 * synth_var_set — MusyX synth: writes a SoundMacro variable.
 *
 * With `isController` set it writes controller `index` of the voice
 * (inpSetExCtrl()); otherwise `index` (0 to 31) selects a per-voice variable
 * (0 to 15, s16 array at offset 384) or a global one (16 to 31, at
 * 0x8004BE98).
 *
 * ROM: 0x80023B50 (140 bytes)
 */
#include "pp_rt.h"

void pp_synth_var_set(u32 voice, u8 isController, u8 index, s16 value);

void pp_synth_var_set(u32 voice, u8 isController, u8 index, s16 value)
{
    {
        if (isController)
            {
                pp_call_v(0x8002165Cu, "iii", "inpSetExCtrl", 3, pp_ai(voice), pp_ai(index), pp_ai((u32)value));
            }
        else
            {
                index = (u8)(index & 31);
                if (index < 16)
                    {
                        pp_st_s16(voice + 384 /*VoiceState.variables180*/ + index * 2u, value);
                    }
                else
                    {
                        pp_st_s16(0x8004BE98u + (u32)(index - 16) * 2u, value);
                    }
            }
    }
}

PPRet pp_thunk_synth_var_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_synth_var_set(a[0].v.i, (u8)a[1].v.i, (u8)a[2].v.i, (s16)a[3].v.i);
    return r;
}
const PPPortInfo pp_info_synth_var_set = { "synth_var_set", 0x80023B50u, "iiii", 'v', 32, pp_thunk_synth_var_set, 'g' };

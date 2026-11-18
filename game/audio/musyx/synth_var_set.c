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
#include "state.h"
#include "rom_calls.h"

void pp_synth_var_set(u32 voice, u8 isController, u8 index, s16 value);

void pp_synth_var_set(u32 voice, u8 isController, u8 index, s16 value)
{
    {
        if (isController)
            {
                inpSetExCtrl(voice, index, value);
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
                        ST(arr_8004BE98, index - 16, word, value);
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

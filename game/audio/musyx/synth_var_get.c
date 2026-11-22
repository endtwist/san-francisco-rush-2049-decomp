/*
 * synth_var_get — MusyX synth: reads a SoundMacro variable.
 *
 * With `isController` set it reads controller `index` of the voice
 * (inpGetExCtrl()); otherwise `index` (0 to 31) selects a per-voice variable
 * (0 to 15, s16 array at offset 384) or a global one (16 to 31, from
 * 0x8004BE98).
 *
 * ROM: 0x80023AD4 (124 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "rom_calls.h"
u16 pp_inpGetExCtrl(const VoiceState *voice, u8 controller);

s16 pp_synth_var_get(VoiceState *voice, u8 isController, u8 index);

s16 pp_synth_var_get(VoiceState *voice, u8 isController, u8 index)
{
    s32 value;
    if (isController)
        return (s16)(u16)pp_inpGetExCtrl(voice, index);
    index = (u8)(index & 31);
    value = index < 16 ? (s32)voice->variables[index] : (s32)arr_8004BE98[index - 16].word;
    return (s16)value;
}

PPRet pp_thunk_synth_var_get(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_synth_var_get((VoiceState *)nat_ptr(a[0].v.i), (u8)a[1].v.i, (u8)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_synth_var_get = { "synth_var_get", 0x80023AD4u, "iii", 'i', 16, pp_thunk_synth_var_get, 'g' };

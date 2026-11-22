/*
 * synth_mcmd_split_vel — SoundMacro command 0x03 (SPLITVEL): if the voice's
 * velocity (top bits of its volume, offset 0x30) is at least the given
 * value, continues at a step of another macro.
 *
 * ROM: 0x80021CDC (128 bytes)
 */
#include "pp_rt.h"
#include "rom_calls.h"
#include "native/types.h"
#include "native/nat.h"
u32 pp_dataGetMacro(u16 key);

u8 pp_synth_mcmd_split_vel(VoiceState *state, MacroCommand *command);

u8 pp_synth_mcmd_split_vel(VoiceState *state, MacroCommand *command)
{
    {
        u32 address;
        if ((state->volume30 >> 16) >= (u8)(command->word0 >> 8))
            {
                if ((address = pp_dataGetMacro((u16)(command->word0 >> 16))) != 0)
                    {
                        (state->command00 = address);
                        (state->current04 = address + (command->word1 & 65535) * 8u);
                    }
            }
        return 0;
    }
}

PPRet pp_thunk_synth_mcmd_split_vel(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_synth_mcmd_split_vel((VoiceState *)nat_ptr(a[0].v.i), (MacroCommand *)nat_obj_at(NAT_SID_MacroCommand, a[1].v.i));
    return r;
}
const PPPortInfo pp_info_synth_mcmd_split_vel = { "synth_mcmd_split_vel", 0x80021CDCu, "ii", 'i', 8, pp_thunk_synth_mcmd_split_vel, 'g' };

/*
 * synth_mcmd_split_mod — SoundMacro command 0x0A (SPLITMOD): if the voice
 * has a MIDI channel and its modulation wheel (top 7 bits) is at least the
 * given value, continues at a step of another macro.
 *
 * ROM: 0x80021D5C (156 bytes)
 */
#include "pp_rt.h"
#include "rom_calls.h"
#include "native/types.h"
#include "native/nat.h"
u32 pp_dataGetMacro(u16 key);
u16 pp_inpGetModulation(VoiceState *voice);

u8 pp_synth_mcmd_split_mod(VoiceState *state, MacroCommand *command);

u8 pp_synth_mcmd_split_mod(VoiceState *state, MacroCommand *command)
{
    {
        u32 address;
        u8 modulation;
        if (state->channel != 255)
            {
                modulation = (u8)((u16)pp_inpGetModulation(state) >> 7);
                if (modulation >= (u8)(command->word0 >> 8))
                    {
                        if ((address = pp_dataGetMacro((u16)(command->word0 >> 16))) != 0)
                            {
                                (state->command00 = address);
                                (state->current04 = address + (command->word1 & 65535) * 8u);
                            }
                    }
            }
        return 0;
    }
}

PPRet pp_thunk_synth_mcmd_split_mod(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_synth_mcmd_split_mod((VoiceState *)nat_ptr(a[0].v.i), (MacroCommand *)nat_obj_at(NAT_SID_MacroCommand, a[1].v.i));
    return r;
}
const PPPortInfo pp_info_synth_mcmd_split_mod = { "synth_mcmd_split_mod", 0x80021D5Cu, "ii", 'i', 8, pp_thunk_synth_mcmd_split_mod, 'g' };

/*
 * synth_mcmd_split_rnd — SoundMacro command 0x13 (SPLITRND): if a random
 * byte from pp_sndRand() is at least the given value, continues at a step of
 * another macro.
 *
 * ROM: 0x80021DF8 (124 bytes)
 */
#include "pp_rt.h"
#include "rom_calls.h"
#include "native/types.h"
#include "native/nat.h"
u16 pp_sndRand(void);
u32 pp_dataGetMacro(u16 key);

u8 pp_synth_mcmd_split_rnd(VoiceState *state, MacroCommand *command);

u8 pp_synth_mcmd_split_rnd(VoiceState *state, MacroCommand *command)
{
    {
        u32 address;
        if ((u8)(u16)pp_sndRand() >= (u8)(command->word0 >> 8))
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

PPRet pp_thunk_synth_mcmd_split_rnd(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_synth_mcmd_split_rnd((VoiceState *)nat_ptr(a[0].v.i), (MacroCommand *)nat_obj_at(NAT_SID_MacroCommand, a[1].v.i));
    return r;
}
const PPPortInfo pp_info_synth_mcmd_split_rnd = { "synth_mcmd_split_rnd", 0x80021DF8u, "ii", 'i', 8, pp_thunk_synth_mcmd_split_rnd, 'g' };

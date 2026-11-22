/*
 * synth_mcmd_trap_event — SoundMacro command 0x28 (TRAP_EVENT): stores a
 * trap target (macro and step, offsets 0x1C and 0x20) that macHandle() jumps
 * to once the voice is keyed off. Does nothing if the macro does not exist.
 *
 * ROM: 0x80021F08 (96 bytes)
 */
#include "pp_rt.h"
#include "rom_calls.h"
#include "native/types.h"
#include "native/nat.h"
u32 pp_dataGetMacro(u16 key);

u8 pp_synth_mcmd_trap_event(VoiceState *state, MacroCommand *command);

u8 pp_synth_mcmd_trap_event(VoiceState *state, MacroCommand *command)
{
    {
        u32 start;
        start = pp_dataGetMacro((u16)((command->word0 >> 16) & 65535));
        if (start != 0)
            {
                (state->trap1C = start);
                (state->trap20 = start + (command->word1 & 65535) * 8u);
            }
        return 0;
    }
}

PPRet pp_thunk_synth_mcmd_trap_event(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_synth_mcmd_trap_event((VoiceState *)nat_ptr(a[0].v.i), (MacroCommand *)nat_obj_at(NAT_SID_MacroCommand, a[1].v.i));
    return r;
}
const PPPortInfo pp_info_synth_mcmd_trap_event = { "synth_mcmd_trap_event", 0x80021F08u, "ii", 'i', 8, pp_thunk_synth_mcmd_trap_event, 'g' };

/*
 * synth_mcmd_set_note — SoundMacro command 0x19 (SETNOTE): sets the voice's
 * note (7 bits) and detune from the command, updates the channel's last note
 * if this is the last started voice, then waits like WAIT with a 0 argument.
 *
 * ROM: 0x800225FC (124 bytes)
 */
#include "pp_rt.h"
#include "rom_calls.h"
#include "records.h"

u8 pp_synth_mcmd_set_note(u32 state, u32 command);

u8 pp_synth_mcmd_set_note(u32 state, u32 command)
{
    {
        STR(rec2_284, state, note, (u16)((u8)(pp_ld_u32(command + 0 /*MacroCommand.word*/ + 0 * 4u) >> 8) & 127));
        pp_st_s8(state + 192 /*MacroState_800225FC.detuneC0*/, (s8)(pp_ld_u32(command + 0 /*MacroCommand.word*/ + 0 * 4u) >> 16));
        if (voiceIsLastStarted(state))
            {
                inpSetMidiLastNote(LDR(rec2_284, state, midi_channel), LDR(rec2_284, state, midi_set), (u8)LDR(rec2_284, state, note));
            }
        pp_st_u32(command + 0 /*MacroCommand.word*/ + 0 * 4u, 4);
        return (u8)synth_mcmd_wait(state, command);
    }
}

PPRet pp_thunk_synth_mcmd_set_note(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_synth_mcmd_set_note(a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_synth_mcmd_set_note = { "synth_mcmd_set_note", 0x800225FCu, "ii", 'i', 8, pp_thunk_synth_mcmd_set_note, 'g' };

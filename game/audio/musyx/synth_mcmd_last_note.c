/*
 * synth_mcmd_last_note — SoundMacro command 0x1A (LASTNOTE): sets the note
 * to the channel's previous note (offset 0xC1) plus a signed byte, clamped
 * to 0..127, sets the detune, updates the channel's last note and then waits
 * like WAIT with a 0 argument.
 *
 * ROM: 0x8002279C (216 bytes)
 */
#include "pp_rt.h"

u8 pp_synth_mcmd_last_note(u32 state, u32 command);

u8 pp_synth_mcmd_last_note(u32 state, u32 command)
{
    {
        pp_st_u16(state + 80 /*MacroState.note50*/, (u16)(pp_ld_u8(state + 193 /*MacroState.lastNoteC1*/) + (s8)(u8)(pp_ld_u32(command + 0 /*MacroCommand.word*/ + 0 * 4u) >> 8)));
        pp_st_u16(state + 80 /*MacroState.note50*/, (u16)((s16)pp_ld_u16(state + 80 /*MacroState.note50*/) < 0 ? 0 : (pp_ld_u16(state + 80 /*MacroState.note50*/) > 127 ? 127 : (s32)pp_ld_u16(state + 80 /*MacroState.note50*/))));
        pp_st_s8(state + 192 /*MacroState.detuneC0*/, (s8)(pp_ld_u32(command + 0 /*MacroCommand.word*/ + 0 * 4u) >> 16));
        if (pp_ld_u8(state + 74 /*MacroState.channel4A*/) != 255)
            {
                pp_call_v(0x80020F4Cu, "iii", "inpSetMidiLastNote", 3, pp_ai(pp_ld_u8(state + 74 /*MacroState.channel4A*/)), pp_ai(pp_ld_u8(state + 75 /*MacroState.set4B*/)), pp_ai((u8)pp_ld_u16(state + 80 /*MacroState.note50*/)));
            }
        pp_st_u32(command + 0 /*MacroCommand.word*/ + 0 * 4u, 4);
        return (u8)pp_call_i(0x8002193Cu, "ii", "synth_mcmd_wait", 2, pp_ai(state), pp_ai(command));
    }
}

PPRet pp_thunk_synth_mcmd_last_note(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_synth_mcmd_last_note(a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_synth_mcmd_last_note = { "synth_mcmd_last_note", 0x8002279Cu, "ii", 'i', 8, pp_thunk_synth_mcmd_last_note, 'g' };

/*
 * synth_mcmd_add_note — SoundMacro command 0x18 (ADDNOTE): sets the note to
 * the current note (or, if the command's flag byte is non-zero, the original
 * note) plus a signed byte, clamped to 0..127, sets the detune, updates the
 * channel's last note if this is the last started voice, then waits like
 * WAIT with a 0 argument.
 *
 * ROM: 0x80022678 (292 bytes)
 */
#include "pp_rt.h"

u8 pp_synth_mcmd_add_note(u32 state, u32 command);

u8 pp_synth_mcmd_add_note(u32 state, u32 command)
{
    {
        if ((u8)(pp_ld_u32(command + 0 /*MacroCommand.word*/ + 0 * 4u) >> 24) == 0)
            {
                pp_st_u16(state + 80 /*MacroState_80022678.note50*/, (u16)(pp_ld_u16(state + 80 /*MacroState_80022678.note50*/) + (s8)(u8)(pp_ld_u32(command + 0 /*MacroCommand.word*/ + 0 * 4u) >> 8)));
            }
        else
            {
                pp_st_u16(state + 80 /*MacroState_80022678.note50*/, (u16)(pp_ld_u16(state + 78 /*MacroState_80022678.originalNote4E*/) + (s8)(u8)(pp_ld_u32(command + 0 /*MacroCommand.word*/ + 0 * 4u) >> 8)));
            }
        pp_st_u16(state + 80 /*MacroState_80022678.note50*/, (u16)((s16)pp_ld_u16(state + 80 /*MacroState_80022678.note50*/) < 0 ? 0 : (pp_ld_u16(state + 80 /*MacroState_80022678.note50*/) > 127 ? 127 : (s32)pp_ld_u16(state + 80 /*MacroState_80022678.note50*/))));
        pp_st_s8(state + 192 /*MacroState_80022678.detuneC0*/, (s8)(pp_ld_u32(command + 0 /*MacroCommand.word*/ + 0 * 4u) >> 16));
        if ((s32)pp_call_i(0x80021764u, "i", "voiceIsLastStarted", 1, pp_ai(state)))
            {
                pp_call_v(0x80020F4Cu, "iii", "inpSetMidiLastNote", 3, pp_ai(pp_ld_u8(state + 74 /*MacroState_80022678.channel4A*/)), pp_ai(pp_ld_u8(state + 75 /*MacroState_80022678.set4B*/)), pp_ai((u8)pp_ld_u16(state + 80 /*MacroState_80022678.note50*/)));
            }
        pp_st_u32(command + 0 /*MacroCommand.word*/ + 0 * 4u, 4);
        return (u8)pp_call_i(0x8002193Cu, "ii", "synth_mcmd_wait", 2, pp_ai(state), pp_ai(command));
    }
}

PPRet pp_thunk_synth_mcmd_add_note(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_synth_mcmd_add_note(a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_synth_mcmd_add_note = { "synth_mcmd_add_note", 0x80022678u, "ii", 'i', 8, pp_thunk_synth_mcmd_add_note, 'g' };

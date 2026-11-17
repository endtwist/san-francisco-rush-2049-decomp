/*
 * synth_mcmd_play_macro — SoundMacro command 0x08 (PLAYMACRO): starts
 * another macro as a child voice.
 *
 * The new macro id and step come from the command; its key is the voice's
 * original note plus a signed byte (clamped, with bit 7 kept for external
 * voices). It is started with macStart() with this voice's volume, pan,
 * channel, set, section and group and linked in as this voice's child (an
 * existing child is chained behind it). An external voice also copies its
 * controllers to the child (synth_fx_ctrls_copy).
 *
 * ROM: 0x80022160 (452 bytes)
 */
#include "pp_rt.h"

u8 pp_synth_mcmd_play_macro(u32 state, u32 command);

u8 pp_synth_mcmd_play_macro(u32 state, u32 command)
{
    {
        u32 macro;
        s32 key;
        u32 child;
        macro = (u8)(pp_ld_u32(command + 0 /*MacroCommand.word*/ + 1 * 4u) >> 24) | ((pp_ld_u32(command + 0 /*MacroCommand.word*/ + 0 * 4u) >> 16) << 16) | (u32)((u8)(pp_ld_u32(command + 0 /*MacroCommand.word*/ + 1 * 4u) >> 16) << 8);
        key = pp_ld_u16(state + 78 /*MacroState.originalNote4E*/) + (s8)(u8)(pp_ld_u32(command + 0 /*MacroCommand.word*/ + 0 * 4u) >> 8);
        key = key < 0 ? 0 : (key > 127 ? 127 : key);
        if (pp_ld_u8(state + 76 /*MacroState.external4C*/))
            key = key | 128;
        pp_st_u8(state + 189 /*MacroState.activeBD*/, 1);
        child = pp_call_i(0x80024988u, "iiiiiiiiiii", "macStart", 11, pp_ai(macro), pp_ai(pp_ld_u16(state + 186 /*MacroState.allocationBA*/)), pp_ai((u8)key), pp_ai((u8)(pp_ld_u32(state + 48 /*MacroState.volume30*/) >> 16)), pp_ai((u8)(pp_ld_u32(state + 56 /*MacroState.panning38*/) >> 16)), pp_ai(pp_ld_u8(state + 74 /*MacroState.channel4A*/)), pp_ai(pp_ld_u8(state + 75 /*MacroState.set4B*/)), pp_ai((u16)pp_ld_u32(command + 0 /*MacroCommand.word*/ + 1 * 4u)), pp_ai(pp_ld_u8(state + 47 /*MacroState.section2F*/)), pp_ai(0), pp_ai(pp_ld_u8(state + 190 /*MacroState.groupBE*/)));
        pp_st_u8(state + 189 /*MacroState.activeBD*/, 0);
        if (child != 4294967295u)
            {
                pp_st_u32(0x8004BEB8u + (u8)child * 416u + 20 /*MacroState.parent14*/, pp_ld_u32(state + 96 /*MacroState.identifier60*/));
                if (pp_ld_u32(state + 16 /*MacroState.child10*/) != 4294967295u)
                    {
                        pp_st_u32(0x8004BEB8u + (u8)child * 416u + 16 /*MacroState.child10*/, pp_ld_u32(state + 16 /*MacroState.child10*/));
                        pp_st_u32(0x8004BEB8u + (u8)pp_ld_u32(state + 16 /*MacroState.child10*/) * 416u + 20 /*MacroState.parent14*/, child);
                    }
                pp_st_u32(state + 16 /*MacroState.child10*/, child);
                if (pp_ld_u8(state + 76 /*MacroState.external4C*/))
                    pp_call_v(0x8001B744u, "ii", "synth_fx_ctrls_copy", 2, pp_ai(0x8004BEB8u + (u8)child * 416u), pp_ai(state));
            }
        return 0;
    }
}

PPRet pp_thunk_synth_mcmd_play_macro(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_synth_mcmd_play_macro(a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_synth_mcmd_play_macro = { "synth_mcmd_play_macro", 0x80022160u, "ii", 'i', 8, pp_thunk_synth_mcmd_play_macro, 'g' };

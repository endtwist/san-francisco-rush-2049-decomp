/*
 * synth_mcmd_set_adsr — SoundMacro command 0x0C (SETADSR): loads an
 * envelope.
 *
 * Fetches the curve named in the command (dataGetCurve()), byte-swaps its
 * four u16 fields (attack, decay, sustain, release), hands them to
 * hwSetADSR() for the voice's hardware voice and sets flag 0x200. Does
 * nothing if the curve is missing.
 *
 * ROM: 0x80022F24 (232 bytes)
 */
#include "pp_rt.h"

u8 pp_synth_mcmd_set_adsr(u32 state, u32 command);

u8 pp_synth_mcmd_set_adsr(u32 state, u32 command)
{
    PP_FRAME(_fp, 8);
    {
        u32 table;
        if ((table = pp_call_i(0x80016E68u, "i", "dataGetCurve", 1, pp_ai((u16)(pp_ld_u32(command + 0 /*MacroCommand.word*/ + 0 * 4u) >> 8)))) != 0)
            {
                pp_st_u16(_fp + 0 + 0 /*Envelope.attack*/, (u16)((pp_ld_u16(table + 0 /*PackedEnvelope.attack*/) >> 8) | (pp_ld_u16(table + 0 /*PackedEnvelope.attack*/) << 8)));
                pp_st_u16(_fp + 0 + 2 /*Envelope.decay*/, (u16)((pp_ld_u16(table + 2 /*PackedEnvelope.decay*/) >> 8) | (pp_ld_u16(table + 2 /*PackedEnvelope.decay*/) << 8)));
                pp_st_u16(_fp + 0 + 4 /*Envelope.sustain*/, (u16)((pp_ld_u16(table + 4 /*PackedEnvelope.sustain*/) >> 8) | (pp_ld_u16(table + 4 /*PackedEnvelope.sustain*/) << 8)));
                pp_st_u16(_fp + 0 + 6 /*Envelope.release*/, (u16)((pp_ld_u16(table + 6 /*PackedEnvelope.release*/) >> 8) | (pp_ld_u16(table + 6 /*PackedEnvelope.release*/) << 8)));
                pp_call_v(0x800148F8u, "ii", "hwSetADSR", 2, pp_ai(pp_ld_u32(state + 96 /*MacroState.identifier60*/) & 255), pp_ai(_fp + 0));
                pp_st_u32(state + 36 /*MacroState.flags24*/, pp_ld_u32(state + 36 /*MacroState.flags24*/) | 512);
            }
        return 0;
    }
}

PPRet pp_thunk_synth_mcmd_set_adsr(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_synth_mcmd_set_adsr(a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_synth_mcmd_set_adsr = { "synth_mcmd_set_adsr", 0x80022F24u, "ii", 'i', 8, pp_thunk_synth_mcmd_set_adsr, 'g' };

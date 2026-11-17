/*
 * synthInitPortamento — MusyX: resets a voice's portamento state.
 *
 * Unless flag 0x80000 is set, the current glide value (offset 0x8C) is
 * cleared or taken from the stored one (offset 0x90), depending on the mode
 * (offset 0x98) and flag 0x2000, and the start pitch is set to the last note
 * shifted left by 16. If the voice has a MIDI channel, the channel's
 * portamento flag is set.
 *
 * ROM: 0x80019BE4 (168 bytes)
 */
#include "pp_rt.h"

void pp_synthInitPortamento(u32 state);

void pp_synthInitPortamento(u32 state)
{
    {
        if (!(pp_ld_u32(state + 36 /*VoiceState.flags*/) & 524288))
            {
                if (pp_ld_u8(state + 152 /*VoiceState.mode98*/) == 1)
                    {
                        if (!(pp_ld_u32(state + 36 /*VoiceState.flags*/) & 8192))
                            pp_st_u32(state + 140 /*VoiceState.current8C*/, 0);
                        else
                            pp_st_u32(state + 140 /*VoiceState.current8C*/, pp_ld_u32(state + 144 /*VoiceState.stored90*/));
                    }
                else
                    {
                        pp_st_u32(state + 140 /*VoiceState.current8C*/, pp_ld_u32(state + 144 /*VoiceState.stored90*/));
                    }
                pp_st_u32(state + 148 /*VoiceState.fixed94*/, (u32)pp_ld_u8(state + 193 /*VoiceState.lastC1*/) << 16);
            }
        if (pp_ld_u8(state + 74 /*VoiceState.channel*/) != 255)
            pp_call_v(0x80020FDCu, "iii", "synth_porta_flag_set", 3, pp_ai(pp_ld_u8(state + 74 /*VoiceState.channel*/)), pp_ai(pp_ld_u8(state + 75 /*VoiceState.set*/)), pp_ai(1));
    }
}

PPRet pp_thunk_synthInitPortamento(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_synthInitPortamento(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_synthInitPortamento = { "synthInitPortamento", 0x80019BE4u, "i", 'v', 32, pp_thunk_synthInitPortamento, 'g' };

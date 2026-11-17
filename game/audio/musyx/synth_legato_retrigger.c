/*
 * synth_legato_retrigger — MusyX synth: re-keys running voices instead of
 * starting new ones.
 *
 * For every voice on the same MIDI channel and set that is still held
 * (key-off not received, or keyed off but the 0x40000000 flag set) and
 * active in hardware, the glide start pitch is set from its current key, its
 * note changes to the new `key` relative to its base key, detune and glide
 * are cleared, and it is relinked into a new voice id chain. Returns the id
 * of the chain, or 0xFFFFFFFF if no voice was found. The last-started voice
 * is updated and the channel's last note stored.
 *
 * ROM: 0x80019C8C (580 bytes)
 */
#include "pp_rt.h"

u32 pp_synth_legato_retrigger(u8 key, u8 channel, u8 set);

u32 pp_synth_legato_retrigger(u8 key, u8 channel, u8 set)
{
    {
        u32 i;
        u32 result;
        u32 previous;
        u32 state;
        u32 last;
        result = 4294967295u;
        for (i = 0, state = 0x8004BEB8u; i < pp_ld_u8(0x8004FA18u); i++, ({ u32 _o = state; state += 416u; _o; }))
            {
                if (pp_ld_u32(state + 96 /*VoiceState_80019C8C.identifier*/) != 4294967295u && pp_ld_u8(state + 74 /*VoiceState_80019C8C.channel*/) == channel && pp_ld_u8(state + 75 /*VoiceState_80019C8C.set*/) == set && (pp_ld_u32(state + 36 /*VoiceState_80019C8C.flags*/) & 16) && (!(pp_ld_u32(state + 36 /*VoiceState_80019C8C.flags*/) & 8) || (pp_ld_u32(state + 36 /*VoiceState_80019C8C.flags*/) & 1073741824)) && (u8)pp_call_i(0x8001467Cu, "i", "hwIsActive", 1, pp_ai(i)))
                    {
                        last = state;
                        pp_st_u32(state + 148 /*VoiceState_80019C8C.pitch*/, ((u32)pp_ld_u16(state + 80 /*VoiceState_80019C8C.key*/) << 16) + (u32)pp_div_s32(pp_ld_s8(state + 192 /*VoiceState_80019C8C.cents*/) * 65536, 100));
                        pp_st_u8(state + 193 /*VoiceState_80019C8C.original_key*/, (u8)pp_ld_u16(state + 80 /*VoiceState_80019C8C.key*/));
                        pp_st_u16(state + 80 /*VoiceState_80019C8C.key*/, (u16)(key + (pp_ld_u16(state + 80 /*VoiceState_80019C8C.key*/) & 255) - (u8)pp_ld_u16(state + 78 /*VoiceState_80019C8C.base_key*/)));
                        pp_st_u16(state + 78 /*VoiceState_80019C8C.base_key*/, key);
                        pp_st_s8(state + 192 /*VoiceState_80019C8C.cents*/, 0);
                        pp_st_u32(state + 140 /*VoiceState_80019C8C.glide*/, 0);
                        pp_st_u32(state + 36 /*VoiceState_80019C8C.flags*/, pp_ld_u32(state + 36 /*VoiceState_80019C8C.flags*/) | 526336);
                        pp_call_v(0x8001EB10u, "i", "vidRemoveVoiceReferences", 1, pp_ai(0x8004BEB8u + i * 416u));
                        if (result == 4294967295u)
                            {
                                pp_st_u32(state + 16 /*VoiceState_80019C8C.child*/, 4294967295u);
                                pp_st_u32(state + 20 /*VoiceState_80019C8C.parent*/, 4294967295u);
                                result = pp_call_i(0x8001ECE0u, "i", "vidMakeNew", 1, pp_ai(0x8004BEB8u + i * 416u));
                                previous = pp_ld_u32(state + 96 /*VoiceState_80019C8C.identifier*/);
                            }
                        else
                            {
                                pp_st_u32(0x8004BEB8u + (previous & 255) * 416u + 16 /*VoiceState_80019C8C.child*/, pp_ld_u32(state + 96 /*VoiceState_80019C8C.identifier*/));
                                pp_st_u32(state + 20 /*VoiceState_80019C8C.parent*/, previous);
                                previous = pp_ld_u32(state + 96 /*VoiceState_80019C8C.identifier*/);
                            }
                    }
            }
        if (result != 4294967295u)
            {
                pp_call_v(0x800217E4u, "i", "voiceSetLastStarted", 1, pp_ai(last));
                pp_call_v(0x80020F4Cu, "iii", "inpSetMidiLastNote", 3, pp_ai(pp_ld_u8(last + 74 /*VoiceState_80019C8C.channel*/)), pp_ai(pp_ld_u8(last + 75 /*VoiceState_80019C8C.set*/)), pp_ai((u8)pp_ld_u16(last + 80 /*VoiceState_80019C8C.key*/)));
            }
        return result;
    }
}

PPRet pp_thunk_synth_legato_retrigger(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_synth_legato_retrigger((u8)a[0].v.i, (u8)a[1].v.i, (u8)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_synth_legato_retrigger = { "synth_legato_retrigger", 0x80019C8Cu, "iii", 'i', 32, pp_thunk_synth_legato_retrigger, 'g' };

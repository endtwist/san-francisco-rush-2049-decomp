/*
 * synthKillAllVoices — MusyX: kills every voice.
 *
 * For each voice with a macro running it is killed (references removed,
 * flags cleared, voice freed); with `preserve_external` set, external voices
 * (sound effects) are skipped. Each hardware voice is then keyed off.
 *
 * Also holds local copies of the helper functions listed below.
 *
 * ROM: 0x8001EB10 (464 bytes)  vidRemoveVoiceReferences
 * ROM: 0x8001F9D0 (72 bytes)  voiceKill
 * ROM: 0x8001FAE4 (204 bytes)  synthKillAllVoices
 */
#include "pp_rt.h"

static void pp_vidRemoveVoiceReferences(u32 state);
static void pp_voiceKill(u32 state);
void pp_synthKillAllVoices(u8 preserve_external);

static void pp_vidRemoveVoiceReferences(u32 state)
{
    {
        pp_call_v(0x80021844u, "i", "voiceResetLastStarted", 1, pp_ai(state));
        if (pp_ld_u32(state + 96 /*VoiceState.identifier60*/) != 4294967295u)
            {
                if (pp_ld_u32(state + 20 /*VoiceState.parent_identifier*/) != 4294967295u)
                    {
                        pp_st_u32(0x8004BEB8u + (pp_ld_u32(state + 20 /*VoiceState.parent_identifier*/) & 255) * 416u + 16 /*VoiceState.next_identifier*/, pp_ld_u32(state + 16 /*VoiceState.next_identifier*/));
                        if (pp_ld_u32(state + 16 /*VoiceState.next_identifier*/) != 4294967295u)
                            {
                                pp_st_u32(0x8004BEB8u + (pp_ld_u32(state + 16 /*VoiceState.next_identifier*/) & 255) * 416u + 20 /*VoiceState.parent_identifier*/, pp_ld_u32(state + 20 /*VoiceState.parent_identifier*/));
                            }
                    }
                else
                    if (pp_ld_u32(state + 16 /*VoiceState.next_identifier*/) != 4294967295u)
                        {
                            pp_st_s32(pp_ld_u32(state + 24 /*VoiceState.entry18*/) + 12 /*SequenceNode.value*/, (s32)pp_ld_u32(state + 16 /*VoiceState.next_identifier*/));
                            pp_st_u32(0x8004BEB8u + (pp_ld_u32(state + 16 /*VoiceState.next_identifier*/) & 255) * 416u + 20 /*VoiceState.parent_identifier*/, 4294967295u);
                            pp_st_u32(0x8004BEB8u + (pp_ld_u32(state + 16 /*VoiceState.next_identifier*/) & 255) * 416u + 24 /*VoiceState.entry18*/, pp_ld_u32(state + 24 /*VoiceState.entry18*/));
                        }
                    else
                        {
                            if (pp_ld_u32(pp_ld_u32(state + 24 /*VoiceState.entry18*/) + 4 /*SequenceNode.previous*/) != 0)
                                {
                                    pp_st_u32(pp_ld_u32(pp_ld_u32(state + 24 /*VoiceState.entry18*/) + 4 /*SequenceNode.previous*/) + 0 /*SequenceNode.next*/, pp_ld_u32(pp_ld_u32(state + 24 /*VoiceState.entry18*/) + 0 /*SequenceNode.next*/));
                                }
                            else
                                {
                                    pp_st_u32(0x80050C50u, pp_ld_u32(pp_ld_u32(state + 24 /*VoiceState.entry18*/) + 0 /*SequenceNode.next*/));
                                }
                            if (pp_ld_u32(pp_ld_u32(state + 24 /*VoiceState.entry18*/) + 0 /*SequenceNode.next*/) != 0)
                                {
                                    pp_st_u32(pp_ld_u32(pp_ld_u32(state + 24 /*VoiceState.entry18*/) + 0 /*SequenceNode.next*/) + 4 /*SequenceNode.previous*/, pp_ld_u32(pp_ld_u32(state + 24 /*VoiceState.entry18*/) + 4 /*SequenceNode.previous*/));
                                }
                            pp_st_u32(pp_ld_u32(state + 24 /*VoiceState.entry18*/) + 0 /*SequenceNode.next*/, pp_ld_u32(0x80050C54u));
                            if (pp_ld_u32(0x80050C54u) != 0)
                                pp_st_u32(pp_ld_u32(0x80050C54u) + 4 /*SequenceNode.previous*/, pp_ld_u32(state + 24 /*VoiceState.entry18*/));
                            pp_st_u32(pp_ld_u32(state + 24 /*VoiceState.entry18*/) + 4 /*SequenceNode.previous*/, 0);
                            pp_st_u32(0x80050C54u, pp_ld_u32(state + 24 /*VoiceState.entry18*/));
                        }
            }
    }
}

static void pp_voiceKill(u32 state)
{
    {
        pp_vidRemoveVoiceReferences(state);
        pp_st_u32(state + 36 /*VoiceState.flags24*/, pp_ld_u32(state + 36 /*VoiceState.flags24*/) & ~3u);
        pp_st_u32(state + 40 /*VoiceState.value28*/, 0);
        pp_call_v(0x8001F6ECu, "i", "voiceFree", 1, pp_ai(state));
    }
}

void pp_synthKillAllVoices(u8 preserve_external)
{
    {
        s32 i;
        for (i = 0; i < pp_ld_u8(0x8004FA18u); i++)
            {
                if (pp_ld_u32(0x8004BEB8u + (u32)i * 416u + 0 /*VoiceState.command00*/) != 0)
                    {
                        if (!preserve_external || (preserve_external && !pp_ld_u8(0x8004BEB8u + (u32)i * 416u + 76 /*VoiceState.external4C*/)))
                            {
                                pp_voiceKill(0x8004BEB8u + (u32)i * 416u);
                                pp_st_u32(0x8004BEB8u + (u32)i * 416u + 0 /*VoiceState.command00*/, 0);
                                pp_st_u32(0x8004BEB8u + (u32)i * 416u + 36 /*VoiceState.flags24*/, pp_ld_u32(0x8004BEB8u + (u32)i * 416u + 36 /*VoiceState.flags24*/) & ~3u);
                            }
                        else
                            {
                                continue;
                            }
                    }
                pp_call_v(0x80014B3Cu, "i", "hwKeyOff", 1, pp_ai((u32)i));
            }
    }
}

PPRet pp_thunk_synthKillAllVoices(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_synthKillAllVoices((u8)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_synthKillAllVoices = { "synthKillAllVoices", 0x8001FAE4u, "i", 'v', 32, pp_thunk_synthKillAllVoices, 'g' };

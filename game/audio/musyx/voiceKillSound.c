/*
 * voiceKillSound — MusyX synth: kills every voice of a public sound id.
 *
 * When the engine is running, walks the sound's voice chain, kills each
 * voice that still has a macro and keys off its hardware voice. Returns 0 if
 * any voice was found, otherwise -1.
 *
 * Also holds local copies of the helper functions listed below.
 *
 * ROM: 0x8001EAA0 (76 bytes)  vid_list_find
 * ROM: 0x8001EB10 (464 bytes)  vidRemoveVoiceReferences
 * ROM: 0x8001EDF4 (64 bytes)  vidGetInternalId
 * ROM: 0x8001F9D0 (72 bytes)  voiceKill
 * ROM: 0x8001FA18 (204 bytes)  voiceKillSound
 */
#include "pp_rt.h"

static u32 pp_vid_list_find(u32 key);
static void pp_vidRemoveVoiceReferences(u32 state);
static s32 pp_vidGetInternalId(u32 key);
static void pp_voiceKill(u32 state);
s32 pp_voiceKillSound(u32 key);

static u32 pp_vid_list_find(u32 key)
{
    {
        u32 node;
        node = pp_ld_u32(0x80050C50u);
        while (node != 0)
            {
                if (key == pp_ld_u32(node + 8 /*SequenceNode.key*/))
                    return node;
                if (key < pp_ld_u32(node + 8 /*SequenceNode.key*/))
                    break;
                node = pp_ld_u32(node + 0 /*SequenceNode.next*/);
            }
        return 0;
    }
}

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

static s32 pp_vidGetInternalId(u32 key)
{
    {
        u32 node;
        if (key != 4294967295u)
            {
                node = pp_vid_list_find(key);
                if (node != 0)
                    return pp_ld_s32(node + 12 /*SequenceNode.value*/);
            }
        return -1;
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

s32 pp_voiceKillSound(u32 key)
{
    {
        s32 result;
        u32 index;
        u32 next;
        result = -1;
        if (pp_ld_u8(0x8002C630u))
            {
                key = (u32)pp_vidGetInternalId(key);
                while (key != 4294967295u)
                    {
                        index = key & 255;
                        next = pp_ld_u32(0x8004BEB8u + index * 416u + 16 /*VoiceState.next_identifier*/);
                        if (key == pp_ld_u32(0x8004BEB8u + index * 416u + 96 /*VoiceState.identifier60*/))
                            {
                                result = 0;
                                if (pp_ld_u32(0x8004BEB8u + index * 416u + 0 /*VoiceState.command00*/) != 0)
                                    {
                                        pp_voiceKill(0x8004BEB8u + index * 416u);
                                    }
                                pp_call_v(0x80014B3Cu, "i", "hwKeyOff", 1, pp_ai((u32)(s32)index));
                            }
                        key = next;
                    }
            }
        return result;
    }
}

PPRet pp_thunk_voiceKillSound(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_voiceKillSound(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_voiceKillSound = { "voiceKillSound", 0x8001FA18u, "i", 'i', 32, pp_thunk_voiceKillSound, 'g' };

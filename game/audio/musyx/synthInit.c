/*
 * synthInit — MusyX: initialises the synth.
 *
 * Stores the mixer rate (0x8004F800), sets 120 bpm for the default set and
 * the mono flag to 0, and resets the 32 voice states (416 bytes each from
 * 0x8004BEB8) and the 32 fader groups (40 bytes each from 0x8004F300; group
 * 31 gets type 1, groups 23 to 30 type 0, the others type 4, and groups 21
 * and 22 start at full volume). Then runs vidInit(), voiceInit() and
 * voiceInitLastStarted() and clears the 16 halfwords at 0x8004BE98.
 *
 * ROM: 0x8001C1D8 (440 bytes)
 */
#include "pp_rt.h"

void pp_synthInit(u32 configuration);

void pp_synthInit(u32 configuration)
{
    {
        s32 i;
        pp_st_s32(0x8004F800u, (s32)configuration);
        pp_st_u32(0x8004F804u, 10240);
        pp_call_v(0x80019A60u, "ii", "synthSetBpm", 2, pp_ai(120), pp_ai(255));
        pp_st_u8(0x8004F2F8u, 0);
        for (i = 0; i < 32; i++)
            {
                pp_st_u32(0x8004BEB8u + (u32)i * 416u + 96 /*VoiceState_80019C8C.identifier*/, 4294967295u);
                pp_st_u32(0x8004BEB8u + (u32)i * 416u + 0 /*VoiceState_80019C8C.command00*/, 0);
                pp_st_u32(0x8004BEB8u + (u32)i * 416u + 36 /*VoiceState_80019C8C.flags*/, 0);
                pp_st_u32(0x8004BEB8u + (u32)i * 416u + 40 /*VoiceState_80019C8C.age28*/, 0);
                pp_st_u8(0x8004BEB8u + (u32)i * 416u + 46 /*VoiceState_80019C8C.channel2E*/, 0);
                pp_st_u16(0x8004BEB8u + (u32)i * 416u + 104 /*VoiceState_80019C8C.loop68*/, 0);
                pp_st_u8(0x8004BEB8u + (u32)i * 416u + 74 /*VoiceState_80019C8C.channel*/, 255);
                pp_st_u32(0x8004BEB8u + (u32)i * 416u + 48 /*VoiceState_80019C8C.volume30*/, 0);
                pp_st_u8(0x8004BEB8u + (u32)i * 416u + 153 /*VoiceState_80019C8C.depth99*/, 128);
                pp_st_u8(0x8004BEB8u + (u32)i * 416u + 154 /*VoiceState_80019C8C.flag9A*/, 0);
                pp_st_u32(0x8004BEB8u + (u32)i * 416u + 56 /*VoiceState_80019C8C.panning38*/, 4128768);
                pp_st_u32(0x8004BEB8u + (u32)i * 416u + 64 /*VoiceState_80019C8C.words40*/ + 0 * 4u, 0);
                pp_st_u32(0x8004BEB8u + (u32)i * 416u + 64 /*VoiceState_80019C8C.words40*/ + 1 * 4u, 0);
                pp_st_u8(0x8004BEB8u + (u32)i * 416u + 72 /*VoiceState_80019C8C.status48*/, 0);
                pp_st_u8(0x8004BEB8u + (u32)i * 416u + 73 /*VoiceState_80019C8C.status49*/, 0);
                pp_st_u8(0x8004BEB8u + (u32)i * 416u + 189 /*VoiceState_80019C8C.activeBD*/, 0);
                pp_st_u8(0x8004BEB8u + (u32)i * 416u + 190 /*VoiceState_80019C8C.groupBE*/, 23);
                pp_st_u32(0x8004BEB8u + (u32)i * 416u + 364 /*VoiceState_80019C8C.word16C*/, 0);
                pp_st_u16(0x8004BEB8u + (u32)i * 416u + 368 /*VoiceState_80019C8C.half170*/, 0);
                pp_st_u32(0x8004BEB8u + (u32)i * 416u + 376 /*VoiceState_80019C8C.word178*/, 0);
                pp_st_u16(0x8004BEB8u + (u32)i * 416u + 380 /*VoiceState_80019C8C.half17C*/, 0);
                pp_st_u32(0x8004BEB8u + (u32)i * 416u + 140 /*VoiceState_80019C8C.glide*/, 100);
                pp_st_u8(0x8004BEB8u + (u32)i * 416u + 152 /*VoiceState_80019C8C.state98*/, 0);
            }
        for (i = 0; i < 32; i++)
            {
                pp_st_u32(0x8004F300u + (u32)i * 40u + 0 /*ChannelState.word00*/, 0);
                pp_st_u32(0x8004F300u + (u32)i * 40u + 4 /*ChannelState.word04*/, 0);
                pp_st_u32(0x8004F300u + (u32)i * 40u + 12 /*ChannelState.pending0C*/, 0);
                pp_st_u8(0x8004F300u + (u32)i * 40u + 20 /*ChannelState.kind14*/, 4);
                pp_st_u32(0x8004F300u + (u32)i * 40u + 24 /*ChannelState.value18*/, 8323072);
            }
        pp_st_u8(0x8004F300u + 31 * 40u + 20 /*ChannelState.kind14*/, 1);
        for (i = 0; i < 8; i++)
            pp_st_u8(0x8004F300u + (u32)(i + 23) * 40u + 20 /*ChannelState.kind14*/, 0);
        pp_st_u32(0x8004F300u + 21 * 40u + 0 /*ChannelState.word00*/, 8323072);
        pp_st_u32(0x8004F300u + 22 * 40u + 0 /*ChannelState.word00*/, 8323072);
        pp_call_v(0x8001E9B0u, "", "vidInit", 0);
        pp_call_v(0x8001F864u, "", "voiceInit", 0);
        for (i = 0; i < 16; i++)
            {
                pp_st_s16(0x8004BE98u + (u32)i * 2u, 0);
            }
        pp_call_v(0x800218CCu, "", "voiceInitLastStarted", 0);
    }
}

PPRet pp_thunk_synthInit(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_synthInit(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_synthInit = { "synthInit", 0x8001C1D8u, "i", 'v', 32, pp_thunk_synthInit, 'g' };

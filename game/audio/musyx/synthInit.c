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
#include "state.h"
#include "rom_calls.h"

void pp_synthInit(u32 configuration);

void pp_synthInit(u32 configuration)
{
    {
        s32 i;
        ST(g_synth.mixer_rate, (s32)configuration);
        pp_st_u32(0x8004F804u, 10240);
        synthSetBpm(120, 255);
        ST(g_synth.mono, 0);
        for (i = 0; i < 32; i++)
            {
                ST(arr_8004BEB8, i, identifier, 4294967295u);
                ST(arr_8004BEB8, i, command00, 0);
                pp_st_u32(0x8004BEB8u + (u32)i * 416u + 36 /*VoiceState_80019C8C.flags*/, 0);
                ST(arr_8004BEB8, i, age28, 0);
                ST(arr_8004BEB8, i, channel2E, 0);
                ST(arr_8004BEB8, i, loop68, 0);
                ST(arr_8004BEB8, i, channel, 255);
                ST(arr_8004BEB8, i, volume30, 0);
                ST(arr_8004BEB8, i, depth99, 128);
                ST(arr_8004BEB8, i, flag9A, 0);
                ST(arr_8004BEB8, i, panning38, 4128768);
                ST(synth_voices, i, pitch_accum, 0);
                ST(arr_8004BEB8, i, words40[1], 0);
                ST(synth_voices, i, pitch_step_reload, 0);
                ST(arr_8004BEB8, i, status49, 0);
                ST(arr_8004BEB8, i, activeBD, 0);
                ST(arr_8004BEB8, i, groupBE, 23);
                pp_st_u32(0x8004BEB8u + (u32)i * 416u + 364 /*VoiceState_80019C8C.word16C*/, 0);
                pp_st_u16(0x8004BEB8u + (u32)i * 416u + 368 /*VoiceState_80019C8C.half170*/, 0);
                pp_st_u32(0x8004BEB8u + (u32)i * 416u + 376 /*VoiceState_80019C8C.word178*/, 0);
                pp_st_u16(0x8004BEB8u + (u32)i * 416u + 380 /*VoiceState_80019C8C.half17C*/, 0);
                ST(arr_8004BEB8, i, glide, 100);
                ST(arr_8004BEB8, i, state98, 0);
            }
        for (i = 0; i < 32; i++)
            {
                ST(arr_8004F300, i, volume, 0);
                ST(arr_8004F300, i, target, 0);
                ST(arr_8004F300, i, time, 0);
                ST(arr_8004F300, i, type, 4);
                ST(arr_8004F300, i, pauseVolume, 8323072);
            }
        pp_st_u8(0x8004F300u + 31 * 40u + 20 /*ChannelState.kind14*/, 1);
        for (i = 0; i < 8; i++)
            ST(arr_8004F300, i + 23, type, 0);
        pp_st_u32(0x8004F300u + 21 * 40u + 0 /*ChannelState.word00*/, 8323072);
        pp_st_u32(0x8004F300u + 22 * 40u + 0 /*ChannelState.word00*/, 8323072);
        vidInit();
        voiceInit();
        for (i = 0; i < 16; i++)
            {
                ST(arr_8004BE98, i, word, 0);
            }
        voiceInitLastStarted();
    }
}

PPRet pp_thunk_synthInit(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_synthInit(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_synthInit = { "synthInit", 0x8001C1D8u, "i", 'v', 32, pp_thunk_synthInit, 'g' };

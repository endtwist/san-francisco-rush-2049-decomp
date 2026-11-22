/*
 * synthInit — MusyX: initialises the synth.
 *
 * Stores the mixer rate (0x8004F800), sets 120 bpm for the default set and
 * the mono flag to 0, and resets the 32 voice states (416 bytes each from
 * 0x8004BEB8) and the 32 fader groups (40 bytes each from 0x8004F300; group
 * 31 gets type 1, groups 23 to 30 type 0, the others type 4, and groups 21
 * and 22 start at full volume). Then runs pp_vidInit(), pp_voiceInit() and
 * pp_voiceInitLastStarted() and clears the 16 halfwords at 0x8004BE98.
 *
 * ROM: 0x8001C1D8 (440 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "rom_calls.h"
#include "musyx_native.h"
void pp_synthSetBpm(u32 value, u8 index);
void pp_vidInit(void);
void pp_voiceInit(void);
void pp_voiceInitLastStarted(void);

void pp_synthInit(u32 configuration);

void pp_synthInit(u32 configuration)
{
    s32 i;
    synth.mixer_rate = (s32)configuration;
    unk_8004F804 = 10240;
    pp_synthSetBpm(120, 255);
    synth.mono = 0;
    for (i = 0; i < 32; i++) {
        VoiceState *voice = &NAT_AT(synth_voice_table, i);
        voice->identifier = 4294967295u;
        voice->command00 = 0;
        voice->flags = 0;
        voice->age28 = 0;
        voice->channel2E = 0;
        voice->loop68 = 0;
        voice->channel = 255;
        voice->volume30 = 0;
        voice->depth99 = 128;
        voice->flag9A = 0;
        voice->panning38 = 4128768;
        voice->words40[0] = 0;
        voice->words40[1] = 0;
        voice->sweepNumber48[0] = 0;
        voice->sweepNumber48[1] = 0;
        voice->activeBD = 0;
        voice->groupBE = 23;
        voice->lfo_vj_period_16C = 0;
        voice->lfo170 = 0;
        voice->lfo_1_period = 0;
        voice->lfo17C = 0;
        voice->glide = 100;
        voice->state98 = 0;
    }
    for (i = 0; i < 32; i++) {
        ChannelState *channel = &NAT_AT(synth_channels, i);
        channel->volume = 0;
        channel->target = 0;
        channel->time = 0;
        channel->type = 4;
        channel->pauseVolume = 8323072;
    }
    synth_channels[31].type = 1;
    for (i = 0; i < 8; i++) {
        NAT_AT(synth_channels, i + 23).type = 0;
    }
    synth_channels[21].volume = 8323072;
    synth_channels[22].volume = 8323072;
    pp_vidInit();
    pp_voiceInit();
    for (i = 0; i < 16; i++) {
        NAT_AT(arr_8004BE98, i).word = 0;
    }
    pp_voiceInitLastStarted();
}

PPRet pp_thunk_synthInit(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_synthInit(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_synthInit = { "synthInit", 0x8001C1D8u, "i", 'v', 32, pp_thunk_synthInit, 'g' };

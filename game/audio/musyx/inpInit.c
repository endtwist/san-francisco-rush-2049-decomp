/*
 * inpInit — MusyX input layer: gives a voice its default input definitions.
 *
 * Sets the nine 18-byte input definitions (from offset 196) to one source
 * each at scale 256: controllers 7 (volume), 10 (pan), 131 (surround pan),
 * 128 (pitch wheel), 132 (doppler), 1 (modulation), 64 (pedal), 65
 * (portamento) and 91 (reverb), in that slot order.
 *
 * ROM: 0x8002106C (228 bytes)
 */
#include "pp_rt.h"

void pp_inpInit(u32 voice);

void pp_inpInit(u32 voice)
{
    {
        pp_st_u8(voice + 196 /*VoiceControls.input*/ + 0 * 18u + 0 /*ControlInput.source*/ + 0 * 4u + 0 /*ControlSource.controller*/, 7);
        pp_st_u8(voice + 196 /*VoiceControls.input*/ + 0 * 18u + 0 /*ControlInput.source*/ + 0 * 4u + 1 /*ControlSource.combine*/, 0);
        pp_st_u16(voice + 196 /*VoiceControls.input*/ + 0 * 18u + 0 /*ControlInput.source*/ + 0 * 4u + 2 /*ControlSource.scale*/, 256);
        pp_st_u8(voice + 196 /*VoiceControls.input*/ + 0 * 18u + 16 /*ControlInput.count*/, 1);
        pp_st_u8(voice + 196 /*VoiceControls.input*/ + 1 * 18u + 0 /*ControlInput.source*/ + 0 * 4u + 0 /*ControlSource.controller*/, 10);
        pp_st_u8(voice + 196 /*VoiceControls.input*/ + 1 * 18u + 0 /*ControlInput.source*/ + 0 * 4u + 1 /*ControlSource.combine*/, 0);
        pp_st_u16(voice + 196 /*VoiceControls.input*/ + 1 * 18u + 0 /*ControlInput.source*/ + 0 * 4u + 2 /*ControlSource.scale*/, 256);
        pp_st_u8(voice + 196 /*VoiceControls.input*/ + 1 * 18u + 16 /*ControlInput.count*/, 1);
        pp_st_u8(voice + 196 /*VoiceControls.input*/ + 2 * 18u + 0 /*ControlInput.source*/ + 0 * 4u + 0 /*ControlSource.controller*/, 131);
        pp_st_u8(voice + 196 /*VoiceControls.input*/ + 2 * 18u + 0 /*ControlInput.source*/ + 0 * 4u + 1 /*ControlSource.combine*/, 0);
        pp_st_u16(voice + 196 /*VoiceControls.input*/ + 2 * 18u + 0 /*ControlInput.source*/ + 0 * 4u + 2 /*ControlSource.scale*/, 256);
        pp_st_u8(voice + 196 /*VoiceControls.input*/ + 2 * 18u + 16 /*ControlInput.count*/, 1);
        pp_st_u8(voice + 196 /*VoiceControls.input*/ + 3 * 18u + 0 /*ControlInput.source*/ + 0 * 4u + 0 /*ControlSource.controller*/, 128);
        pp_st_u8(voice + 196 /*VoiceControls.input*/ + 3 * 18u + 0 /*ControlInput.source*/ + 0 * 4u + 1 /*ControlSource.combine*/, 0);
        pp_st_u16(voice + 196 /*VoiceControls.input*/ + 3 * 18u + 0 /*ControlInput.source*/ + 0 * 4u + 2 /*ControlSource.scale*/, 256);
        pp_st_u8(voice + 196 /*VoiceControls.input*/ + 3 * 18u + 16 /*ControlInput.count*/, 1);
        pp_st_u8(voice + 196 /*VoiceControls.input*/ + 5 * 18u + 0 /*ControlInput.source*/ + 0 * 4u + 0 /*ControlSource.controller*/, 1);
        pp_st_u8(voice + 196 /*VoiceControls.input*/ + 5 * 18u + 0 /*ControlInput.source*/ + 0 * 4u + 1 /*ControlSource.combine*/, 0);
        pp_st_u16(voice + 196 /*VoiceControls.input*/ + 5 * 18u + 0 /*ControlInput.source*/ + 0 * 4u + 2 /*ControlSource.scale*/, 256);
        pp_st_u8(voice + 196 /*VoiceControls.input*/ + 5 * 18u + 16 /*ControlInput.count*/, 1);
        pp_st_u8(voice + 196 /*VoiceControls.input*/ + 6 * 18u + 0 /*ControlInput.source*/ + 0 * 4u + 0 /*ControlSource.controller*/, 64);
        pp_st_u8(voice + 196 /*VoiceControls.input*/ + 6 * 18u + 0 /*ControlInput.source*/ + 0 * 4u + 1 /*ControlSource.combine*/, 0);
        pp_st_u16(voice + 196 /*VoiceControls.input*/ + 6 * 18u + 0 /*ControlInput.source*/ + 0 * 4u + 2 /*ControlSource.scale*/, 256);
        pp_st_u8(voice + 196 /*VoiceControls.input*/ + 6 * 18u + 16 /*ControlInput.count*/, 1);
        pp_st_u8(voice + 196 /*VoiceControls.input*/ + 7 * 18u + 0 /*ControlInput.source*/ + 0 * 4u + 0 /*ControlSource.controller*/, 65);
        pp_st_u8(voice + 196 /*VoiceControls.input*/ + 7 * 18u + 0 /*ControlInput.source*/ + 0 * 4u + 1 /*ControlSource.combine*/, 0);
        pp_st_u16(voice + 196 /*VoiceControls.input*/ + 7 * 18u + 0 /*ControlInput.source*/ + 0 * 4u + 2 /*ControlSource.scale*/, 256);
        pp_st_u8(voice + 196 /*VoiceControls.input*/ + 7 * 18u + 16 /*ControlInput.count*/, 1);
        pp_st_u8(voice + 196 /*VoiceControls.input*/ + 8 * 18u + 0 /*ControlInput.source*/ + 0 * 4u + 0 /*ControlSource.controller*/, 91);
        pp_st_u8(voice + 196 /*VoiceControls.input*/ + 8 * 18u + 0 /*ControlInput.source*/ + 0 * 4u + 1 /*ControlSource.combine*/, 0);
        pp_st_u16(voice + 196 /*VoiceControls.input*/ + 8 * 18u + 0 /*ControlInput.source*/ + 0 * 4u + 2 /*ControlSource.scale*/, 256);
        pp_st_u8(voice + 196 /*VoiceControls.input*/ + 8 * 18u + 16 /*ControlInput.count*/, 1);
        pp_st_u8(voice + 196 /*VoiceControls.input*/ + 4 * 18u + 0 /*ControlInput.source*/ + 0 * 4u + 0 /*ControlSource.controller*/, 132);
        pp_st_u8(voice + 196 /*VoiceControls.input*/ + 4 * 18u + 0 /*ControlInput.source*/ + 0 * 4u + 1 /*ControlSource.combine*/, 0);
        pp_st_u16(voice + 196 /*VoiceControls.input*/ + 4 * 18u + 0 /*ControlInput.source*/ + 0 * 4u + 2 /*ControlSource.scale*/, 256);
        pp_st_u8(voice + 196 /*VoiceControls.input*/ + 4 * 18u + 16 /*ControlInput.count*/, 1);
    }
}

PPRet pp_thunk_inpInit(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_inpInit(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_inpInit = { "inpInit", 0x8002106Cu, "i", 'v', 32, pp_thunk_inpInit, 'g' };

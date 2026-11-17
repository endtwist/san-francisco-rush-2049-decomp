/*
 * hwInitSamplePlayback — MusyX hardware layer: sets a voice up to play a
 * sample.
 *
 * Resets the voice (hw_voice_reset), optionally restores the default
 * envelope fields (both time words 0, scale 1.0, release count 20), then
 * copies the SampleInfo's data address, start offset, length, loop start,
 * loop length and format into the voice record. The tail length after the
 * loop is length - loop length - loop start, forced to 0 if it is under 10
 * or the sample does not loop. If the data address is outside the KSEG0
 * region (top nibble not 8) the voice's flag bit 0 is set.
 *
 * ROM: 0x800146B4 (488 bytes)
 */
#include "pp_rt.h"

void pp_hwInitSamplePlayback(u32 index, u32 sample, u8 reset);

void pp_hwInitSamplePlayback(u32 index, u32 sample, u8 reset)
{
    {
        pp_call_v(0x80011C1Cu, "ii", "hw_voice_reset", 2, pp_ai((u16)index), pp_ai(0));
        if (reset)
            {
                pp_st_u16(pp_ld_u32(0x80038294u) + index * 104u + 32 /*AudioState.ramp20*/, 0);
                pp_st_u16(pp_ld_u32(0x80038294u) + index * 104u + 34 /*AudioState.ramp22*/, 0);
                pp_st_f32(pp_ld_u32(0x80038294u) + index * 104u + 36 /*AudioState.scale24*/, 1.0f);
                pp_st_u16(pp_ld_u32(0x80038294u) + index * 104u + 40 /*AudioState.steps28*/, 20);
            }
        pp_st_u32(pp_ld_u32(0x80038294u) + index * 104u + 44 /*AudioState.data2C*/, pp_ld_u32(sample + 4 /*SampleInfo.data*/));
        pp_st_f64(pp_ld_u32(0x80038294u) + index * 104u + 8 /*AudioState.position08*/, (f64)pp_ld_u32(sample + 8 /*SampleInfo.offset*/));
        pp_st_u32(pp_ld_u32(0x80038294u) + index * 104u + 16 /*AudioState.position10*/, pp_st_u32(pp_ld_u32(0x80038294u) + index * 104u + 20 /*AudioState.position14*/, pp_ld_u32(sample + 8 /*SampleInfo.offset*/)));
        pp_st_u32(pp_ld_u32(0x80038294u) + index * 104u + 48 /*AudioState.length30*/, pp_ld_u32(sample + 12 /*SampleInfo.length*/));
        pp_st_u32(pp_ld_u32(0x80038294u) + index * 104u + 52 /*AudioState.loopStart34*/, pp_ld_u32(sample + 16 /*SampleInfo.loopStart*/));
        pp_st_u32(pp_ld_u32(0x80038294u) + index * 104u + 56 /*AudioState.loopLength38*/, pp_ld_u32(sample + 20 /*SampleInfo.loopLength*/));
        pp_st_u8(pp_ld_u32(0x80038294u) + index * 104u + 93 /*AudioState.format5D*/, pp_ld_u8(sample + 24 /*SampleInfo.format*/));
        if (pp_ld_u32(pp_ld_u32(0x80038294u) + index * 104u + 56 /*AudioState.loopLength38*/) != 0)
            {
                pp_st_u32(pp_ld_u32(0x80038294u) + index * 104u + 60 /*AudioState.tail3C*/, pp_ld_u32(pp_ld_u32(0x80038294u) + index * 104u + 48 /*AudioState.length30*/) - pp_ld_u32(pp_ld_u32(0x80038294u) + index * 104u + 56 /*AudioState.loopLength38*/) - pp_ld_u32(pp_ld_u32(0x80038294u) + index * 104u + 52 /*AudioState.loopStart34*/));
                if (pp_ld_u32(pp_ld_u32(0x80038294u) + index * 104u + 60 /*AudioState.tail3C*/) < 10)
                    pp_st_u32(pp_ld_u32(0x80038294u) + index * 104u + 60 /*AudioState.tail3C*/, 0);
            }
        else
            {
                pp_st_u32(pp_ld_u32(0x80038294u) + index * 104u + 60 /*AudioState.tail3C*/, 0);
            }
        if ((pp_ld_u32(sample + 4 /*SampleInfo.data*/) & 4026531840u) != 2147483648u)
            {
                ({ u32 _t1 = pp_ld_u32(0x80038294u) + index * 104u + 2 /*AudioState.flags*/; pp_st_u16(_t1, (u16)(pp_ld_u16(_t1) | 1)); });
            }
    }
}

PPRet pp_thunk_hwInitSamplePlayback(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_hwInitSamplePlayback(a[0].v.i, a[1].v.i, (u8)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_hwInitSamplePlayback = { "hwInitSamplePlayback", 0x800146B4u, "iii", 'v', 32, pp_thunk_hwInitSamplePlayback, 'g' };

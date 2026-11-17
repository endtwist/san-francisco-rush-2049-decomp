/*
 * dataGetSample — MusyX: finds a sample and fills in a SampleInfo record.
 *
 * Searches every registered sample directory (count 0x800385A0, table
 * 0x800385A8) for `identifier` by binary search over its 28-byte records. On
 * a hit the SampleInfo gets the sample rate, data address, offset 0, length
 * (low 24 bits of the length/format word), loop start and length, and the
 * format (the word's top byte); returns 0. Returns -1 if no directory has
 * the id.
 *
 * ROM: 0x80016CF0 (336 bytes)
 */
#include "pp_rt.h"

s32 pp_dataGetSample(u16 identifier, u32 sample);

s32 pp_dataGetSample(u16 identifier, u32 sample)
{
    {
        s32 i;
        u32 record;
        u32 payload;
        pp_st_u16(0x80042648u, identifier);
        for (i = 0; i < pp_ld_s32(0x800385A0u); i++)
            {
                record = pp_call_i(0x8001E864u, "iiiii", "sndBSearch", 5, pp_ai(0x80042648u), pp_ai(pp_ld_u32(0x800385A8u + (u32)i * 12u + 0 /*RegisteredSamples.records*/)), pp_ai((u32)(s32)pp_ld_u16(0x800385A8u + (u32)i * 12u + 8 /*RegisteredSamples.count*/)), pp_ai(28u), pp_ai(0x80016CE0u));
                if (record != 0)
                    {
                        payload = record + 12 /*SampleRecord.descriptor*/;
                        pp_st_u32(sample + 0 /*SampleInfo.frequency*/, pp_ld_u32(payload + 0 /*SamplePayload.frequency*/));
                        pp_st_u32(sample + 4 /*SampleInfo.data*/, pp_ld_u32(record + 8 /*SampleRecord.data*/));
                        pp_st_u32(sample + 8 /*SampleInfo.offset*/, 0);
                        pp_st_u32(sample + 16 /*SampleInfo.loopStart*/, pp_ld_u32(payload + 8 /*SamplePayload.loopStart*/));
                        pp_st_u32(sample + 12 /*SampleInfo.length*/, pp_ld_u32(payload + 4 /*SamplePayload.lengthFormat*/) & 16777215);
                        pp_st_u32(sample + 20 /*SampleInfo.loopLength*/, pp_ld_u32(payload + 12 /*SamplePayload.loopLength*/));
                        pp_st_u8(sample + 24 /*SampleInfo.format*/, (u8)(pp_ld_u32(payload + 4 /*SamplePayload.lengthFormat*/) >> 24));
                        pp_st_u32(0x80042668u, payload);
                        pp_st_u32(0x80042664u, record);
                        return 0;
                    }
                pp_st_u32(0x80042664u, record);
            }
        return -1;
    }
}

PPRet pp_thunk_dataGetSample(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_dataGetSample((u16)a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_dataGetSample = { "dataGetSample", 0x80016CF0u, "ii", 'i', 32, pp_thunk_dataGetSample, 'g' };

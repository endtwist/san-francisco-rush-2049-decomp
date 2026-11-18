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
#include "state.h"
#include "rom_calls.h"
#include "records.h"

s32 pp_dataGetSample(u16 identifier, u32 sample);

s32 pp_dataGetSample(u16 identifier, u32 sample)
{
    {
        s32 i;
        u32 record;
        u32 payload;
        pp_st_u16(0x80042648u, identifier);
        for (i = 0; i < LD(data_registry.sample_dir_count); i++)
            {
                record = sndBSearch(0x80042648u, LD(arr_800385A8, i, records), (s32)LD(arr_800385A8, i, count), 28u, 0x80016CE0u);
                if (record != 0)
                    {
                        payload = record + 12 /*SampleRecord.descriptor*/;
                        STR(unk_80056208, sample, frequency, pp_ld_u32(payload + 0 /*SamplePayload.frequency*/));
                        STR(unk_80056208, sample, data, LDR(heap_80097798_5472, record, data));
                        STR(unk_80056208, sample, offset, 0);
                        STR(unk_80056208, sample, loopstart, LDR(heap_80097798_5472, payload, data));
                        STR(unk_80056208, sample, length, LDR(heap_80097798_5472, payload, offset) & 16777215);
                        STR(unk_80056208, sample, looplength, LDR(heap_80097798_5472, payload, looplength));
                        STR(unk_80056208, sample, format, (u8)(LDR(heap_80097798_5472, payload, offset) >> 24));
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

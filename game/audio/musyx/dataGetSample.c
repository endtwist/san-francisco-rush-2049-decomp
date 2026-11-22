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
#include "native/types.h"
#include "musyx_native.h"
#include "rom_calls.h"
u32 pp_sndBSearch(u32 key, u32 base, s32 count, s32 size, u32 compare);

s32 pp_dataGetSample(u16 identifier, unk_80056208_t *sample);

s32 pp_dataGetSample(u16 identifier, unk_80056208_t *sample)
{
    s32 i;
    SampleRecord *record;
    MX_CHECK_COUNT(data_registry_800385A0.sample_dir_count, arr_800385A8);
    unk_80042648.key = identifier;
    for (i = 0; i < data_registry_800385A0.sample_dir_count; i++) {
        record = MX_PTR(SampleRecord, pp_sndBSearch(MX_ADDR(&unk_80042648), arr_800385A8[i].records, (s32)arr_800385A8[i].count, 28u, 0x80016CE0u));
        if (record != NULL) {
            sample->frequency = record->frequency;
            sample->data = record->data;
            sample->offset = 0;
            sample->loopstart = record->payload_data;
            sample->length = record->payload_offset & 16777215;
            sample->looplength = record->looplength;
            sample->format = (u8)(record->payload_offset >> 24);
            unk_80042668 = MX_ADDR(&record->frequency);
            unk_80042664 = MX_ADDR(record);
            return 0;
        }
        unk_80042664 = MX_ADDR(record);
    }
    return -1;
}

PPRet pp_thunk_dataGetSample(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_dataGetSample((u16)a[0].v.i, (unk_80056208_t *)nat_ptr(a[1].v.i));
    return r;
}
const PPPortInfo pp_info_dataGetSample = { "dataGetSample", 0x80016CF0u, "ii", 'i', 32, pp_thunk_dataGetSample, 'g' };

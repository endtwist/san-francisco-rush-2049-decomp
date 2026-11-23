/*
 * dataGetSample — MusyX: finds a sample and fills in a SampleInfo record.
 *
 * Searches every registered sample directory (sample_dir_count entries of
 * sample_dir_table) for `identifier` by binary search over its SampleRecords. On
 * a hit the SampleInfo gets the sample rate, data address, start offset 0, length
 * (low 24 bits of the length/format word), loop start and length, and the
 * format (the word's top byte); returns 0. Returns -1 if no directory has
 * the id.
 *
 * ROM: 0x80016CF0 (336 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "musyx_native.h"
#include "musyx_search.h"

s32 pp_dataGetSample(u16 identifier, SampleInfo *sample);

s32 pp_dataGetSample(u16 identifier, SampleInfo *sample)
{
    s32 i;
    SampleRecord *record;
    MX_CHECK_COUNT(data_sample_registry.sample_dir_count, sample_dir_table);
    sample_search_key.key = identifier;
    for (i = 0; i < data_sample_registry.sample_dir_count; i++) {
        record = (SampleRecord *)pp_sndBSearch(&sample_search_key.key, sample_dir_table[i].records, (s32)sample_dir_table[i].count, sizeof(SampleRecord), snd_sdir_compare);
        if (record != NULL) {
            sample->frequency = record->frequency;
            sample->data = record->data;
            sample->offset = 0;
            sample->loopstart = record->payload_data;
            sample->length = record->payload_offset & 16777215;
            sample->looplength = record->looplength;
            sample->format = (u8)(record->payload_offset >> 24);
            sample_frequency_addr = MX_ADDR(&record->frequency);
            sample_search_result = MX_ADDR(record);
            return 0;
        }
        sample_search_result = MX_ADDR(record);
    }
    return -1;
}

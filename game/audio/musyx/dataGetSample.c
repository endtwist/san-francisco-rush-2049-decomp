/*
 * dataGetSample — MusyX: finds a sample and fills in a SampleInfo record.
 *
 * Searches every registered sample directory (sample_dir_count entries of
 * sample_dir_table) for `identifier` by binary search over its records (musyx_native.h: sdir_*). On
 * a hit the SampleInfo gets the sample rate, data address, start offset 0, length
 * (low 24 bits of the length/format word), loop start and length, and the
 * format (the word's top byte); returns 0. Returns -1 if no directory has
 * the id.
 *
 * ROM: 0x80016CF0 (336 bytes)
 */
#include "native/types.h"
#include "musyx_native.h"
#include "musyx_search.h"
#include "musyx.h"

s32 pp_dataGetSample(u16 identifier, SampleInfo *sample)
{
    s32 i;
    u8 *record;
    MX_CHECK_COUNT(data_sample_registry.sample_dir_count, sample_dir_table);
    sample_search_key.key = identifier;
    for (i = 0; i < data_sample_registry.sample_dir_count; i++) {
        record = (u8 *)pp_sndBSearch(&sample_search_key.key, sample_dir_table[i].records, (s32)sample_dir_table[i].count, SDIR_RECORD_SIZE, snd_sdir_compare);
        if (record != NULL) {
            sample->frequency = sdir_frequency(record);
            sample->data = sdir_data(record);
            sample->offset = 0;
            sample->loopstart = sdir_loopstart(record);
            sample->length = sdir_length_format(record) & 0xFFFFFF;
            sample->looplength = sdir_looplength(record);
            sample->format = (u8)(sdir_length_format(record) >> 24);
            sample_frequency_addr = MX_ADDR(record + SDIR_DESCRIPTOR);
            sample_search_result = MX_ADDR(record);
            return 0;
        }
        sample_search_result = MX_ADDR(record);
    }
    return -1;
}

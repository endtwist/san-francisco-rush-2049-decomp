/*
 * nl_samplebank.c -- SampleBank / SampleSource (nl_samplebank.h).
 */
#include "native/loaders/nl_samplebank.h"


void nl_samplebank_open(NlSampleBank *b, const NlRes *samples_res, u32 rom_base)
{
    b->pool = samples_res ? nl_res_samples(samples_res) : NULL;
    b->rom_base = rom_base;
}

u32 nl_samplebank_read(const NlSampleBank *b, NlSampleSource s, u8 *dst, u32 n)
{
    if (s.kind != SRC_BANK || !b->pool || s.offset > b->pool->size) return 0;
    if (n > b->pool->size - s.offset) return 0;
    memcpy(dst, b->pool->bytes + s.offset, n);
    return n;
}

/*
 * nl_samplebank.c -- SampleBank / SampleSource (nl_samplebank.h).
 */
#include "native/loaders/nl_samplebank.h"

#define CART_SEG 0xB0000000u

void nl_samplebank_open(NlSampleBank *b, const NlRes *samples_res, u32 rom_base)
{
    b->pool = samples_res ? nl_res_samples(samples_res) : NULL;
    b->rom_base = rom_base;
}

/* The only place that tests the segment nibble of the N64 word. A cartridge word is BANK when it lies in [rom_base, rom_base + size) of
 * the cartridge window; one outside the bank is NONE (its offset holds the word) so it still round-trips. */
NlSampleSource nl_sample_source_from_word(const NlSampleBank *b, u32 word)
{
    NlSampleSource s = { SRC_NONE, word, 0 };
    if ((word & 0xF0000000u) == CART_SEG) {
        u32 cart = word & 0x0FFFFFFFu;
        u32 size = b->pool ? b->pool->size : 0xFFFFFFFFu;
        if (cart >= b->rom_base && cart - b->rom_base < size) {
            s.kind = SRC_BANK;
            s.offset = cart - b->rom_base;
        }
    } else if ((word & 0xC0000000u) == 0x80000000u) {
        s.kind = SRC_RESIDENT;
        s.offset = word & 0x3FFFFFFFu;
    }
    return s;
}

u32 nl_sample_source_to_word(const NlSampleBank *b, NlSampleSource s)
{
    switch (s.kind) {
    case SRC_BANK: return CART_SEG + b->rom_base + s.offset;
    case SRC_RESIDENT: return 0x80000000u | s.offset;
    default: return s.offset;
    }
}

u32 nl_samplebank_read(const NlSampleBank *b, NlSampleSource s, u8 *dst, u32 n)
{
    if (s.kind != SRC_BANK || !b->pool || s.offset > b->pool->size) return 0;
    if (n > b->pool->size - s.offset) return 0;
    memcpy(dst, b->pool->bytes + s.offset, n);
    return n;
}

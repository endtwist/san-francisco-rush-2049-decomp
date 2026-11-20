/*
 * nl_samplebank.h -- SampleBank and SampleSource: where the bytes of a sample come from, without cartridge addresses.
 *
 * The original game names a sample's bytes by an address word: 0xB0000000 | (bank offset + the sample's offset in the bank) for a sample
 * streamed from the cartridge, a 0x80xxxxxx address for one that is resident in RAM. Every test of "is it streamed" was a test of the
 * top nibble of that word (design_decisions.tsv: cart-address, region-mask). The native form is a value:
 *
 *   SampleSource { kind, offset, length }
 *     kind    SRC_BANK      the bytes are in the sample bank at `offset` (the bank is the resource id 9, samples format)
 *             SRC_STREAM    the bytes come from a stream the platform layer opens (the sample is read once, in order)
 *             SRC_RESIDENT  the bytes are in memory the game holds (`offset` is the host-side handle's index, not an address)
 *             SRC_NONE      no source (a word that names none of the three: a value the game never reads as a source)
 *     offset  byte offset inside the bank (SRC_BANK); for SRC_RESIDENT the word's low 30 bits (a KSEG0 or KSEG1 address: the segment bit 30 is 0); otherwise the word itself
 *     length  bytes (0 when the source does not say)
 *
 * SampleBank is the resource handle of the bank: the loader's extent (NlSamples) and the cartridge offset the bank starts at (0x39B40: what
 * audio_init stores and the sample directory adds to every offset). Everything that needs the old word (a state word the serializer maps
 * byte for byte, a callee that still takes it) goes through nl_sample_source_from_word / nl_sample_source_to_word, which are the only
 * place that looks at the nibble: those two are the boundary to the N64 word, and they round-trip every 32-bit value.
 */
#ifndef NL_SAMPLEBANK_H
#define NL_SAMPLEBANK_H
#include "native/loaders/nl_core.h"
#include "native/loaders/nl_formats.h"

enum { SRC_NONE = 0, SRC_BANK = 1, SRC_STREAM = 2, SRC_RESIDENT = 3 };

typedef struct NlSampleSource {
    u8  kind;
    u32 offset;
    u32 length;
} NlSampleSource;

typedef struct NlSampleBank {
    const NlSamples *pool;     /* NULL: the bank is not loaded (reads fail) */
    u32 rom_base;              /* the cartridge offset the bank starts at (0x39B40) */
} NlSampleBank;

/* a bank over the loader's samples resource (id 9); rom_base as audio_init stores it */
void nl_samplebank_open(NlSampleBank *b, const NlRes *samples_res, u32 rom_base);
/* the source a sample-directory / cache word names: BANK for a cartridge address inside the bank (offset = word - 0xB0000000 - rom_base),
 * RESIDENT for a KSEG0/KSEG1 RAM address, otherwise NONE with offset = the word (so to_word gives it back) */
static inline NlSampleSource nl_sample_source_from_word(const NlSampleBank *b, u32 word)
{
    NlSampleSource s = { SRC_NONE, word, 0 };
    if ((word & 0xF0000000u) == 0xB0000000u) {            /* the cartridge segment */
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
static inline u32 nl_sample_source_to_word(const NlSampleBank *b, NlSampleSource s)
{
    switch (s.kind) {
    case SRC_BANK: return 0xB0000000u + b->rom_base + s.offset;
    case SRC_RESIDENT: return 0x80000000u | s.offset;
    default: return s.offset;
    }
}
/* the bytes [offset, offset + n) of a BANK source copied to dst; returns the bytes copied (0: not a bank source or out of range) */
u32 nl_samplebank_read(const NlSampleBank *b, NlSampleSource s, u8 *dst, u32 n);
/* the one bank of the game: audio_init opens it over the samples resource (rom_base 0x39B40, pool set); until then it names no samples */
extern NlSampleBank nl_sample_bank;
/* a source that sits in the bank at bank offset `off` for `len` bytes */
static inline NlSampleSource nl_sample_source_bank(u32 off, u32 len) { NlSampleSource s = { SRC_BANK, off, len }; return s; }
#endif

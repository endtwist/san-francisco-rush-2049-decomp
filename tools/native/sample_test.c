/*
 * sample_test.c -- SampleSource / SampleBank (game/native/loaders/nl_samplebank.h).
 *
 *   sample_test [RESOURCES_DIR]
 *
 * 1. the word codec round-trips: nl_sample_source_to_word(from_word(w)) == w for 40 million words (every top-nibble pattern, the edges of
 *    the bank window, random words) with the bank closed and with a bank of a fake extent;
 * 2. the kinds: a cartridge word inside the bank is BANK with offset word - 0xB0000000 - rom_base, a RAM word is RESIDENT, the rest NONE;
 * 3. (with the resources folder) the real sample bank, resource id 9: loaded by the native loader, a BANK source reads the same bytes
 *    as the file at that offset, a read past the end copies nothing.
 * Exit 0 iff everything holds. The layout of NlSampleSource / NlSampleBank is the one of the generated SampleSource / SampleBank
 * (heap_types.spec); that is asserted below.
 */
#include "native/loaders/nl_samplebank.h"
#include "native/types.h"
#include <stdio.h>
#include <stdlib.h>
#include "../../game/core/test/rdram_mirror.h"   /* the memory image of the test and export tools (gc_r* / gc_w*, dumps, fixtures) */

_Static_assert(sizeof(NlSampleSource) == sizeof(SampleSource), "SampleSource size");
_Static_assert(offsetof(NlSampleSource, kind) == offsetof(SampleSource, kind), "SampleSource.kind");
_Static_assert(offsetof(NlSampleSource, offset) == offsetof(SampleSource, offset), "SampleSource.offset");
_Static_assert(offsetof(NlSampleSource, length) == offsetof(SampleSource, length), "SampleSource.length");

u8 *gc_rdram;
u8 *pp_scratch;
u32 pp_sp;
u8 *pp_p_slow(u32 a, u32 n) { fprintf(stderr, "pp_p_slow 0x%08X +%u\n", a, n); abort(); }
void pp_fault(const char *what, u32 addr) { fprintf(stderr, "FAULT %s 0x%08X\n", what, addr); abort(); }

static int bad;
#define CHECK(c, ...) do { if (!(c)) { bad++; if (bad < 20) { printf("FAIL: "); printf(__VA_ARGS__); printf("\n"); } } } while (0)

static u32 rng = 12345;
static u32 rnd(void) { rng = rng * 1664525u + 1013904223u; return rng ^ (rng >> 15); }

static void roundtrip(const NlSampleBank *b, const char *what)
{
    u32 n = 0;
    for (u32 hi = 0; hi < 16; hi++)                       /* every top nibble, with window edges and random low bits */
        for (u32 i = 0; i < 2500000; i++, n++) {
            u32 lo = i < 64 ? i : (i < 128 ? 0x0FFFFFFFu - (i - 64) : (i < 256 ? b->rom_base + (i - 128) - 64 : rnd() & 0x0FFFFFFFu));
            u32 w = (hi << 28) | (lo & 0x0FFFFFFFu);
            NlSampleSource s = nl_sample_source_from_word(b, w);
            CHECK(nl_sample_source_to_word(b, s) == w, "%s: word %08X -> kind %d offset %08X -> %08X", what, w, s.kind, s.offset, nl_sample_source_to_word(b, s));
        }
    printf("round trip %-10s %u words ok\n", what, n);
}

int main(int argc, char **argv)
{
    NlSampleBank closed = { NULL, 0x39B40u };
    static const u8 fake_bytes[16] = { 1, 2, 3 };
    NlSamples fake = { 0x2D2A30u, fake_bytes };
    NlSampleBank open = { &fake, 0x39B40u };
    roundtrip(&closed, "closed");
    roundtrip(&open, "bank");
    NlSampleSource s;
    s = nl_sample_source_from_word(&open, 0xB0039B40u);
    CHECK(s.kind == SRC_BANK && s.offset == 0, "bank start: kind %d offset %u", s.kind, s.offset);
    s = nl_sample_source_from_word(&open, 0xB0039B40u + 0x2D2A30u - 1);
    CHECK(s.kind == SRC_BANK && s.offset == 0x2D2A30u - 1, "bank last byte");
    s = nl_sample_source_from_word(&open, 0xB0039B40u + 0x2D2A30u);
    CHECK(s.kind == SRC_NONE, "one past the bank is none");
    s = nl_sample_source_from_word(&open, 0xB0039B3Fu);
    CHECK(s.kind == SRC_NONE, "one before the bank is none");
    s = nl_sample_source_from_word(&open, 0x80123456u);
    CHECK(s.kind == SRC_RESIDENT && s.offset == 0x00123456u, "KSEG0 is resident");
    s = nl_sample_source_from_word(&open, 0xA0123456u);
    CHECK(s.kind == SRC_RESIDENT, "KSEG1 is resident");
    s = nl_sample_source_from_word(&open, 0x00123456u);
    CHECK(s.kind == SRC_NONE, "a low word is none");
    u8 buf[4];
    CHECK(nl_samplebank_read(&open, nl_sample_source_bank(0, 3), buf, 3) == 3 && buf[0] == 1 && buf[1] == 2 && buf[2] == 3, "read from the extent");
    CHECK(nl_samplebank_read(&open, nl_sample_source_bank(0x2D2A30u - 1, 2), buf, 2) == 0, "read past the end copies nothing");
    CHECK(nl_samplebank_read(&open, nl_sample_source_from_word(&open, 0x80123456u), buf, 1) == 0, "a resident source is not read from the bank");
    printf("kinds and reads on a fake extent ok\n");

    const char *dir = argc > 1 ? argv[1] : "Rush2049-Mac/Resources";
    char path[512];
    snprintf(path, sizeof path, "%s/data/res/009_musyx_samples.bin", dir);
    FILE *f = fopen(path, "rb");
    if (!f) {
        printf("real bank skipped: no %s\n", path);
    } else {
        fseek(f, 0, SEEK_END);
        size_t n = (size_t)ftell(f);
        fseek(f, 0, SEEK_SET);
        u8 *file = malloc(n);
        CHECK(fread(file, 1, n, f) == n, "read the file");
        fclose(f);
        NlLoadParams p = { .base = 0x80300000u, .flags = 0, .mirror = 0, .first = 1 };
        const char *err = NULL;
        NlRes *r = nl_res_load(9, file, n, &p, &err);
        CHECK(r != NULL, "load resource 9: %s", err ? err : "?");
        if (r) {
            NlSampleBank b;
            nl_samplebank_open(&b, r, 0x39B40u);
            CHECK(b.pool && b.pool->size == n, "extent size %u vs file %zu", b.pool ? b.pool->size : 0, n);
            for (int k = 0; k < 2000 && b.pool; k++) {
                u32 off = rnd() % (u32)n, len = 1 + rnd() % 64;
                if (len > n - off) len = (u32)n - off;
                u8 out[64];
                NlSampleSource src = nl_sample_source_from_word(&b, nl_sample_source_to_word(&b, nl_sample_source_bank(off, len)));
                CHECK(src.kind == SRC_BANK && src.offset == off, "word round trip of bank offset %u", off);
                CHECK(nl_samplebank_read(&b, src, out, len) == len && memcmp(out, file + off, len) == 0, "bytes at %u differ from the file", off);
            }
            printf("real bank (%zu bytes): 2000 random reads equal the file\n", n);
            nl_res_free(r);
        }
        free(file);
    }
    printf(bad ? "FAILED (%d)\n" : "ok\n", bad);
    return bad ? 1 : 0;
}

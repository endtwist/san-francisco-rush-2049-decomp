/*
 * ser_test.c -- the serializer on its own (no game): image -> native -> image over RDRAM images from a file or random.
 *
 *   cc ... game/native/native_layout.c game/native/native_ser.c tools/native/ser_test.c -o ser_test
 *   ser_test [--random N SEED] [FILE.rdram ...]
 *
 * For every image: nat_import, nat_compose (copy, poison every mapped byte, export) and a byte comparison with the original;
 * a second image is composed from the first compose (idempotence); the one-home-per-byte property (sum of member sizes ==
 * size of the merged mapped ranges); pointer statistics. Exit 0 iff every image round-trips.
 */
#include "native/nat.h"
#include "../tools/native/harness/nat_ser.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../../game/core/test/rdram_mirror.h"   /* the memory image of the test and export tools (gc_r* / gc_w*, dumps, fixtures) */

void pp_fault(const char *what, u32 addr) { fprintf(stderr, "FAULT %s 0x%08X\n", what, addr); abort(); }
u8 *pp_scratch;

typedef struct { u64 bytes; u32 n; } Acc;
static void acc_cb(u32 phys, u32 len, void *ud) { (void)phys; Acc *a = ud; a->bytes += len; a->n++; }

static u8 *g_img, *g_out;

static int check(const char *name)
{
    nat_import(g_img);
    NatStats st = nat_stats;
    nat_compose(g_img, g_out);
    u32 bad = 0, first = 0;
    for (u32 i = 0; i < GC_RDRAM_SIZE; i++) if (g_out[i] != g_img[i]) { if (!bad) first = i; bad++; }
    Acc a = { 0, 0 };
    nat_each_mapped(acc_cb, &a);
    u64 mb = nat_member_bytes();
    printf("%-40s %s  bad_bytes=%u%s  mapped=%llu bytes in %u ranges (members %llu%s)  ptr=%u (member %u, null %u, token %u)\n", name, bad ? "FAIL" : "ok  ", bad,
           bad ? "" : "", (unsigned long long)a.bytes, a.n, (unsigned long long)mb, mb == a.bytes ? ", one home per byte" : ", OVERLAP",
           st.ptr_fields, st.ptr_member, st.ptr_null, st.ptr_token);
    if (bad) printf("  first bad byte at 0x%08X: image %02X, composed %02X\n", 0x80000000u | first, g_img[first], g_out[first]);
    /* idempotence: import the composed image, compose again */
    nat_import(g_out);
    u8 *out2 = malloc(GC_RDRAM_SIZE);
    nat_compose(g_out, out2);
    int same = !memcmp(out2, g_out, GC_RDRAM_SIZE);
    free(out2);
    if (!same) { printf("  second round trip differs\n"); return 1; }
    return bad != 0 || mb != a.bytes;
}

int main(int argc, char **argv)
{
    g_img = malloc(GC_RDRAM_SIZE);
    g_out = malloc(GC_RDRAM_SIZE);
    int rc = 0;
    {   /* a pointer into the caller's frame (nat_cell) maps back to its N64 address (text_draw passes frame strings on) */
        static u8 scr[0x40000];
        nat_scratch_import(scr);
        u32 a = 0x8081A670u;
        u32 *c = nat_cell(a);
        void *q = nat_ptr(a + 0);
        if (q != (void *)c || nat_map_n64(c) != a) { printf("FAIL frame cell: map_n64 %08X, want %08X\n", nat_map_n64(c), a); rc = 1; }
        else printf("PASS frame cell round trip\n");
    }
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--random") && i + 2 < argc) {
            int n = atoi(argv[++i]);
            unsigned seed = (unsigned)atoi(argv[++i]);
            for (int k = 0; k < n; k++) {
                srand(seed + (unsigned)k);
                for (u32 j = 0; j < GC_RDRAM_SIZE; j++) g_img[j] = (u8)rand();
                /* make some pointer words valid addresses */
                for (u32 j = 0; j + 4 <= GC_RDRAM_SIZE; j += 4 * (1 + (u32)(rand() & 63))) {
                    u32 v = 0x80000000u | ((u32)rand() & 0x7FFFFC);
                    g_img[j] = (u8)(v >> 24); g_img[j + 1] = (u8)(v >> 16); g_img[j + 2] = (u8)(v >> 8); g_img[j + 3] = (u8)v;
                }
                char nm[64];
                snprintf(nm, sizeof nm, "random seed %u", seed + (unsigned)k);
                rc |= check(nm);
            }
        } else {
            FILE *f = fopen(argv[i], "rb");
            if (!f || fread(g_img, 1, GC_RDRAM_SIZE, f) != GC_RDRAM_SIZE) { fprintf(stderr, "cannot read %s\n", argv[i]); return 2; }
            fclose(f);
            rc |= check(argv[i]);
        }
    }
    return rc;
}

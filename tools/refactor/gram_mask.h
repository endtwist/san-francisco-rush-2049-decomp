/* tools/refactor/gram_mask.h — G-ram exclusion list (tools/refactor/gram.py --native-head).
 *
 * The runner (tools/playable/run.c, and the base revision's run.c, into which gram.py inserts this header) hashes and dumps the
 * RDRAM image and the scratch region of every field through gram_mask_rdram / gram_mask_scratch. With $GRAM_MASK naming a file
 * (tools/refactor/gram_native_exclusions.tsv), the bytes of the listed ranges are zero in what is hashed and dumped; without it the
 * image goes through unchanged. A line: "region lo hi name reason evidence" (tab separated; lo, hi hex, hi inclusive, N64
 * addresses); '#' starts a comment. region rdram | scratch: every byte of the range is zeroed. region stackptr: in the RDRAM range,
 * every aligned word whose value is a shadow-stack address (0x80800000..0x8083FFFF: the reference's stack locals; the native image
 * writes 0x80800000 for a pointer to a host stack local, kernel_image.c) is zeroed, any other word is compared. Both runs of a
 * session read the same file, so the listed bytes compare equal on both sides and every other byte is compared as before.
 * $GRAM_MASK_KNOWN names a second list, of divergences already reported: the runner then writes a second line per field, "K field hash", the
 * RDRAM hash with those ranges left out as well (gram_mask_rdram_known), so one run gives the first divergence and the first one after them.
 */
#ifndef GRAM_MASK_H
#define GRAM_MASK_H
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct { unsigned scratch, stackptr, known; unsigned lo, hi; } GramMaskRange;
static GramMaskRange *gram_mask_ranges;
static int gram_mask_n = -1, gram_mask_cap;
static unsigned char *gram_mask_buf[3];

static void gram_mask_read(const char *fn, unsigned known)
{
    char line[2048];
    FILE *f;
    if (!fn || !*fn) return;
    if (!(f = fopen(fn, "r"))) { fprintf(stderr, "gram_mask: cannot read %s\n", fn); exit(2); }
    while (fgets(line, sizeof line, f)) {
        char reg[16];
        unsigned lo, hi;
        if (line[0] == '#' || sscanf(line, "%15s %x %x", reg, &lo, &hi) != 3) continue;
        if (strcmp(reg, "rdram") && strcmp(reg, "scratch") && strcmp(reg, "stackptr")) continue;
        if (gram_mask_n == gram_mask_cap) {
            gram_mask_cap = gram_mask_cap ? gram_mask_cap * 2 : 64;
            gram_mask_ranges = realloc(gram_mask_ranges, (size_t)gram_mask_cap * sizeof *gram_mask_ranges);
        }
        gram_mask_ranges[gram_mask_n].scratch = !strcmp(reg, "scratch");
        gram_mask_ranges[gram_mask_n].stackptr = !strcmp(reg, "stackptr");
        gram_mask_ranges[gram_mask_n].known = known;
        gram_mask_ranges[gram_mask_n].lo = lo;
        gram_mask_ranges[gram_mask_n].hi = hi;
        gram_mask_n++;
    }
    fclose(f);
}

/* $GRAM_MASK: the exclusion list; $GRAM_MASK_KNOWN: the reported divergences (tools/refactor/gram_native_known.tsv), left out of the
 * second RDRAM hash only (gram_mask_rdram_known) */
static void gram_mask_load(void)
{
    gram_mask_n = 0;
    gram_mask_read(getenv("GRAM_MASK"), 0);
    gram_mask_read(getenv("GRAM_MASK_KNOWN"), 1);
}

/* the image with the listed ranges of the region zeroed (a copy), or the image itself when nothing is listed for it; with_known: the known
 * divergences as well (RDRAM only) */
static const unsigned char *gram_mask_apply(const unsigned char *img, unsigned size, unsigned base, int scratch, int with_known)
{
    int any = 0, b = with_known ? 2 : scratch;
    if (gram_mask_n < 0) gram_mask_load();
    for (int i = 0; i < gram_mask_n; i++) any |= (int)gram_mask_ranges[i].scratch == scratch && (with_known || !gram_mask_ranges[i].known);
    if (!any) return img;
    if (!gram_mask_buf[b]) gram_mask_buf[b] = malloc(size);
    memcpy(gram_mask_buf[b], img, size);
    for (int i = 0; i < gram_mask_n; i++) {
        const GramMaskRange *r = &gram_mask_ranges[i];
        unsigned lo = (r->lo & 0x1FFFFFFFu) - (base & 0x1FFFFFFFu), hi = (r->hi & 0x1FFFFFFFu) - (base & 0x1FFFFFFFu);
        if ((int)r->scratch != scratch || (r->known && !with_known) || lo >= size) continue;
        if (hi >= size) hi = size - 1;
        if (!r->stackptr) { memset(gram_mask_buf[b] + lo, 0, hi - lo + 1); continue; }
        for (unsigned a = (lo + 3) & ~3u; a + 3 <= hi; a += 4) {
            unsigned char *w = gram_mask_buf[b] + a;
            unsigned v = (unsigned)w[0] << 24 | (unsigned)w[1] << 16 | (unsigned)w[2] << 8 | w[3];
            if (v >= 0x80800000u && v < 0x80840000u) memset(w, 0, 4);
        }
    }
    return gram_mask_buf[b];
}
static int gram_mask_has_known(void) { const char *k = getenv("GRAM_MASK_KNOWN"); return k && *k; }
#define gram_mask_rdram(img, size) gram_mask_apply((const unsigned char *)(img), (size), 0x80000000u, 0, 0)
#define gram_mask_rdram_known(img, size) gram_mask_apply((const unsigned char *)(img), (size), 0x80000000u, 0, 1)
#define gram_mask_scratch(img, size) gram_mask_apply((const unsigned char *)(img), (size), 0x80800000u, 1, 0)
#endif

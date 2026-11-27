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

/* $GRAM_SCAN=DIR, $GRAM_SCAN_SIDE=base|head (tools/refactor/gram.py --scan): every divergence of a session in one head run. The runner calls
 * gram_scan_field for every hashed field with the image both lists leave out (gram_mask_rdram_known).
 *   base: DIR/base.pages, per field the hashes of its 2048 pages of 4 KB (u32 field, then 2048 u64)
 *   head: with DIR/base.pages present, a page whose hash differs from the base's at that field while it was equal at the previous field (an onset)
 *         is written to DIR/head/F_PPP.bin and listed in DIR/onsets.txt ("field page"); at most 3 onsets per page and 6000 in all
 *   base again (the replay, DIR/onsets.txt present): the listed pages are written to DIR/base/F_PPP.bin */
enum { GRAM_PAGES = 2048, GRAM_PAGE = 4096 };
static FILE *gram_scan_out, *gram_scan_ref, *gram_scan_list;
static int gram_scan_state = -1, gram_scan_replay;   /* -1 unset, 0 off, 1 on */
static unsigned char gram_scan_was[GRAM_PAGES], gram_scan_count[GRAM_PAGES];
static unsigned gram_scan_total, gram_scan_next_field = 0xFFFFFFFFu, gram_scan_next_page;
static char gram_scan_dir[1024];
static unsigned long long gram_page_hash(const unsigned char *p)
{
    unsigned long long h = 0xCBF29CE484222325ull;
    for (unsigned i = 0; i < GRAM_PAGE; i += 8) { unsigned long long w; memcpy(&w, p + i, 8); h ^= w; h *= 0x100000001B3ull; h ^= h >> 31; }
    return h;
}
static void gram_scan_write_page(const char *side, unsigned field, unsigned page, const unsigned char *img)
{
    char fn[1200];
    FILE *f;
    snprintf(fn, sizeof fn, "%s/%s/%u_%u.bin", gram_scan_dir, side, field, page);
    if ((f = fopen(fn, "wb"))) { fwrite(img + (size_t)page * GRAM_PAGE, 1, GRAM_PAGE, f); fclose(f); }
}
static void gram_scan_next(void)
{
    if (!gram_scan_list || fscanf(gram_scan_list, "%u %u", &gram_scan_next_field, &gram_scan_next_page) != 2) gram_scan_next_field = 0xFFFFFFFFu;
}
static void gram_scan_field(unsigned field, const unsigned char *img)
{
    char fn[1200];
    if (gram_scan_state < 0) {
        const char *d = getenv("GRAM_SCAN"), *side = getenv("GRAM_SCAN_SIDE");
        gram_scan_state = 0;
        if (!d || !*d || !side) return;
        snprintf(gram_scan_dir, sizeof gram_scan_dir, "%s", d);
        if (!strcmp(side, "base")) {
            snprintf(fn, sizeof fn, "%s/onsets.txt", d);
            if ((gram_scan_list = fopen(fn, "r"))) { gram_scan_replay = 1; gram_scan_next(); }
            else { snprintf(fn, sizeof fn, "%s/base.pages", d); gram_scan_out = fopen(fn, "wb"); }
        } else {
            snprintf(fn, sizeof fn, "%s/base.pages", d);
            gram_scan_ref = fopen(fn, "rb");
            snprintf(fn, sizeof fn, "%s/onsets.txt", d);
            gram_scan_list = gram_scan_ref ? fopen(fn, "w") : NULL;
        }
        gram_scan_state = 1;
    }
    if (!gram_scan_state) return;
    if (gram_scan_replay) {
        while (gram_scan_next_field != 0xFFFFFFFFu && gram_scan_next_field <= field) {
            if (gram_scan_next_field == field) gram_scan_write_page("base", field, gram_scan_next_page, img);
            gram_scan_next();
        }
        return;
    }
    if (gram_scan_out) {
        unsigned long long h[GRAM_PAGES];
        for (unsigned p = 0; p < GRAM_PAGES; p++) h[p] = gram_page_hash(img + (size_t)p * GRAM_PAGE);
        fwrite(&field, 4, 1, gram_scan_out); fwrite(h, 8, GRAM_PAGES, gram_scan_out); fflush(gram_scan_out);
        return;
    }
    if (gram_scan_ref && gram_scan_list) {
        unsigned rf;
        unsigned long long h[GRAM_PAGES];
        if (fread(&rf, 4, 1, gram_scan_ref) != 1 || fread(h, 8, GRAM_PAGES, gram_scan_ref) != GRAM_PAGES || rf != field) { fclose(gram_scan_ref); gram_scan_ref = NULL; return; }
        for (unsigned p = 0; p < GRAM_PAGES; p++) {
            int differs = gram_page_hash(img + (size_t)p * GRAM_PAGE) != h[p];
            if (differs && !gram_scan_was[p] && gram_scan_count[p] < 3 && gram_scan_total < 6000) {
                gram_scan_write_page("head", field, p, img);
                fprintf(gram_scan_list, "%u %u\n", field, p); fflush(gram_scan_list);
                gram_scan_count[p]++; gram_scan_total++;
            }
            gram_scan_was[p] = (unsigned char)differs;
        }
    }
}
#endif

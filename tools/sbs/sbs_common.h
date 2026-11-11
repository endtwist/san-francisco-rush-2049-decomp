/* tools/sbs/sbs_common.h — shared by the emulator frontend (tools/sbs/emu/m64sbs.c) and the
 * playable runner's --sbs hooks (tools/playable/run.c) so both sides hash, mask and log input
 * identically (docs/081). Header-only; DEVELOPMENT ONLY.
 *
 * Alignment point ("sbs frame" n): the n-th entry of game_loop 0x800FD464 since power-on
 * (n = 0 is the first). Emulator: the game thread's `jal 0x800FD464` (0x80002514, nop delay
 * slot) seen by the core's jump hook. Runner: pp_port_reach_hook on port 0x800FD464.
 *
 * Input log ("sbs input", text): lines "N PAD BUTTONS X Y" — from sbs frame N on, pad PAD
 * (0..3) returns BUTTONS (N64 controller bits: A 8000 B 4000 Z 2000 START 1000 DU 0800 DD 0400
 * DL 0200 DR 0100 L 0020 R 0010 CU 0008 CD 0004 CL 0002 CR 0001, hex) and stick X, Y (decimal).
 * Every SI read the game makes between game_loop entries N and N+1 returns that value.
 *
 * Hash file (binary, little-endian): per sbs frame one record
 *   u32 magic 'SBS1', u32 n, u32 vi_field, u32 state(0x801174B4), u64 block[SBS_NBLK]
 * block[i] = hash of the 32-bit big-endian words of RDRAM [i*SBS_BLK, (i+1)*SBS_BLK) with every
 * word of the mask (tools/sbs/expected.txt) replaced by 0 (BOOT:* entries only in frames 0..2). */
#ifndef SBS_COMMON_H
#define SBS_COMMON_H
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define SBS_RAM   0x800000u
#define SBS_BLK   0x4000u
#define SBS_NBLK  (SBS_RAM / SBS_BLK)
#define SBS_MAGIC 0x31534253u

typedef struct { uint32_t magic, n, field, state; uint64_t blk[SBS_NBLK]; } SbsRec;

/* ---- mask: one byte per word (1 = expected-different, excluded) ---- */
static uint8_t *sbs_mask_load(const char *path, int *nranges)
{
    uint8_t *m = calloc(SBS_RAM / 4, 1);
    int n = 0;
    FILE *f = path ? fopen(path, "r") : NULL;
    if (path && !f) { fprintf(stderr, "sbs: cannot open mask %s\n", path); exit(2); }
    char l[512];
    while (f && fgets(l, sizeof l, f)) {
        unsigned lo, hi;
        char cls[64] = "";
        if (l[0] == '#' || sscanf(l, "%x %x %63s", &lo, &hi, cls) < 2) continue;
        uint8_t v = strncmp(cls, "BOOT:", 5) ? 1 : 2;   /* BOOT:* entries: frames 0..SBS_BOOT_N-1 only */
        lo &= 0x7FFFFFu; hi = ((hi - 1) & 0x7FFFFFu) + 1;
        for (unsigned a = lo & ~3u; a < hi && a < SBS_RAM; a += 4) if (m[a >> 2] != 1) m[a >> 2] = v;
        n++;
    }
    if (f) fclose(f);
    if (nranges) *nranges = n;
    return m;
}

/* words: host pointer to 8 MB; be = 1: bytes are big-endian (runner mirror), 0: host-order
 * words (mupen's dram). The hash is over word VALUES, so both layouts give the same result. */
/* LOAD_IN_FLIGHT (dynamic expected class, docs/081 sec. 4): the buffer of every resource slot that is
 * allocated but not loaded yet (slot table 0x80156D38, 64 x 20 bytes: +0 loaded, +6 id, +0xC buffer;
 * size 0x8002E580[id] rounded to 32). The emulator's loader fills it over many VIs (inflate / DMA), the
 * host at once at the VI the emulator finished (sbs_runner.h load sync): its content is not valid
 * until the loaded byte is set, on either side. Computed from each side's own slot table. */
static uint32_t sbs_rd(const uint32_t *words, int be, uint32_t a) { uint32_t v = words[(a & 0x7FFFFCu) >> 2]; return be ? __builtin_bswap32(v) : v; }
static int sbs_inflight(const uint32_t *words, int be, uint32_t *lo, uint32_t *hi, int max)
{
    int n = 0;
    for (uint32_t i = 0; i < 64 && n < max; i++) {
        uint32_t s = 0x156D38u + i * 20u, w0 = sbs_rd(words, be, s), w4 = sbs_rd(words, be, s + 4), p = sbs_rd(words, be, s + 12);
        if (!p || (w0 >> 24) != 0) continue;
        uint32_t id = (w4 >> 8) & 0xFF, size = (sbs_rd(words, be, 0x2E580u + id * 4u) + 0x1Fu) & ~0x1Fu;
        if (size == 0 || size > SBS_RAM) continue;
        lo[n] = p & 0x7FFFFCu; hi[n] = (p & 0x7FFFFFu) + size; n++;
    }
    return n;
}
#define SBS_BOOT_N 3   /* frames 0..2: the first game_loop entries, before the sync has any effect */
static void sbs_hash(const uint32_t *words, int be, const uint8_t *mask, uint64_t *out, uint32_t n)
{
    uint8_t lim = n < SBS_BOOT_N ? 2 : 1;
    uint32_t flo[64], fhi[64]; int nf = sbs_inflight(words, be, flo, fhi, 64);
    for (uint32_t b = 0; b < SBS_NBLK; b++) {
        uint64_t h = 0x9E3779B97F4A7C15ull ^ b;
        const uint32_t *w = words + b * (SBS_BLK / 4);
        const uint8_t *m = mask + b * (SBS_BLK / 4);
        uint32_t blo = b * SBS_BLK, bhi = blo + SBS_BLK; int fl = 0;
        for (int k = 0; k < nf; k++) if (flo[k] < bhi && fhi[k] > blo) fl = 1;
        for (uint32_t i = 0; i < SBS_BLK / 4; i++) {
            uint32_t v = w[i];
            if (be) v = __builtin_bswap32(v);
            if (m[i] && m[i] <= lim) v = 0;
            if (fl) { uint32_t a = blo + i * 4; for (int k = 0; k < nf; k++) if (a >= flo[k] && a < fhi[k]) { v = 0; break; } }
            h = (h ^ v) * 0x100000001B3ull;
            h ^= h >> 29;
        }
        out[b] = h;
    }
}

/* ---- input log ---- */
typedef struct { uint32_t n; int pad; uint16_t b; int8_t x, y; } SbsIn;
static SbsIn *sbs_in; static int sbs_nin;
static void sbs_input_load(const char *path)
{
    FILE *f = fopen(path, "r");
    if (!f) { fprintf(stderr, "sbs: cannot open input %s\n", path); exit(2); }
    char l[256]; int cap = 0;
    while (fgets(l, sizeof l, f)) {
        unsigned n, p, b; int x = 0, y = 0;
        if (l[0] == '#' || sscanf(l, "%u %u %x %d %d", &n, &p, &b, &x, &y) < 3) continue;
        if (sbs_nin == cap) { cap = cap ? cap * 2 : 1024; sbs_in = realloc(sbs_in, cap * sizeof *sbs_in); }
        sbs_in[sbs_nin++] = (SbsIn){ n, (int)(p & 3), (uint16_t)b, (int8_t)x, (int8_t)y };
    }
    fclose(f);
}
/* value of pad p at sbs frame n (entries sorted by n as written) */
static void sbs_input_at(uint32_t n, int p, uint16_t *b, int8_t *x, int8_t *y)
{
    *b = 0; *x = 0; *y = 0;
    for (int i = 0; i < sbs_nin && sbs_in[i].n <= n; i++)
        if (sbs_in[i].pad == p) { *b = sbs_in[i].b; *x = sbs_in[i].x; *y = sbs_in[i].y; }
}
/* traced words (SBS_TRACE / --sbs-trace "ADDR,ADDR,..."): appended to every frames.txt line */
static uint32_t sbs_trace_a[64]; static int sbs_ntrace;
static void sbs_trace_parse(const char *s)
{
    while (s && *s && sbs_ntrace < 64) {
        char *e; unsigned long a = strtoul(s, &e, 16);
        if (e == s) break;
        sbs_trace_a[sbs_ntrace++] = (uint32_t)a & 0x7FFFFCu;
        s = *e == ',' ? e + 1 : e;
    }
}
/* parse "a,b,c-d" into a membership test */
static int sbs_in_list(const char *list, uint32_t n)
{
    if (!list) return 0;
    const char *p = list;
    while (*p) {
        char *e; unsigned long a = strtoul(p, &e, 0), b = a;
        if (e == p) return 0;
        if (*e == '-') { p = e + 1; b = strtoul(p, &e, 0); }
        if (n >= a && n <= b) return 1;
        p = e; if (*p == ',') p++; else break;
    }
    return 0;
}
#endif

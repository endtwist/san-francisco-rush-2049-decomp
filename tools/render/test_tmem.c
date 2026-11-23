/* tools/render/test_tmem.c — LOADTILE destination wrap (game/render
 * rdl_tmem.c) against a direct model of the RDP write order ( P5,
 * live-lane audit): every row r = 0..h-1 and byte k of the rectangle goes to
 * TMEM byte ((dst + r*pitch + k) ^ (r odd ? 4 : 0)) & 0xFFF in order, later
 * writes win (32-bit texels: RG at & 0x7FF, BA at + 0x800). The model has no
 * bounds at all; rdl_tmem_loadtile skips only writes that a later one
 * overwrites, so the 4 KB must be identical. Cases: wrapping rectangles
 * (h * pitch > 4 KB, the old "first rows only" cap), pitch 0, odd row counts,
 * 1024-row tiles, every texel size, plus a seeded random sweep.
 *   test_tmem            exit 0 = all identical */
#include "rdl.h"
#include "rdl_internal.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint8_t ram[1u << 22];

static void model(uint8_t tm[4096], uint32_t timg, uint32_t timg_w, uint32_t siz, uint32_t tmem_w, uint32_t line,
                  uint32_t uls, uint32_t ult, uint32_t lrs, uint32_t lrt)
{
    uint32_t w = ((lrs - uls) & 0x3FFu) + 1, h = ((lrt - ult) & 0x3FFu) + 1;
    uint32_t row_bytes = (w << siz) >> 1, pitch = line * 8, dst = tmem_w * 8;
    for (uint32_t r = 0; r < h; r++) {
        uint32_t src = timg + ((((ult + r) * timg_w + uls) << siz) >> 1);
        uint32_t sw = (r & 1) ? 4u : 0u;
        if (siz == 3) {
            for (uint32_t i = 0; i < w; i++) {
                uint32_t a = ((dst + r * pitch + i * 2) ^ sw) & 0x7FF, s = (src + i * 4) & 0x7FFFFF;
                tm[a] = ram[s]; tm[a + 1] = ram[s + 1]; tm[0x800 + a] = ram[s + 2]; tm[0x801 + a] = ram[s + 3];
            }
        } else {
            for (uint32_t k = 0; k < row_bytes; k++) tm[((dst + r * pitch + k) ^ sw) & 0xFFF] = ram[(src + k) & 0x7FFFFF];
        }
    }
}

static int one(const char *name, uint32_t siz, uint32_t timg_w, uint32_t tmem_w, uint32_t line,
               uint32_t uls, uint32_t ult, uint32_t lrs, uint32_t lrt, int verbose)
{
    static RdlCtx c;
    uint8_t ref[4096];
    memset(&c, 0, sizeof c);
    c.mem = rdl_mem_from_image(ram, (uint32_t)sizeof ram);   /* the display-list reader takes its pages from the image */
    c.timg = 0x80100000u; c.timg_w = (uint16_t)timg_w; c.timg_siz = (uint8_t)siz;
    c.tile[3].tmem = (uint16_t)tmem_w; c.tile[3].line = (uint16_t)line;
    for (int i = 0; i < 4096; i++) c.tmem[i] = ref[i] = (uint8_t)(0xA5 ^ i);
    model(ref, c.timg & 0x7FFFFF, timg_w, siz, tmem_w, line, uls, ult, lrs, lrt);
    uint32_t w0 = 0xF4000000u | (uls << 2) << 12 | (ult << 2);
    uint32_t w1 = 3u << 24 | (lrs << 2) << 12 | (lrt << 2);
    rdl_tmem_loadtile(&c, w0, w1);
    int bad = memcmp(c.tmem, ref, 4096) != 0;
    rdl_mem_free(c.mem);
    if (bad || verbose) {
        int first = -1, n = 0;
        for (int i = 0; i < 4096; i++) if (c.tmem[i] != ref[i]) { if (first < 0) first = i; n++; }
        printf("%s %s: siz %u timg_w %u tmem %u line %u rect (%u,%u)-(%u,%u)%s", bad ? "FAIL" : "ok", name, siz, timg_w,
               tmem_w, line, uls, ult, lrs, lrt, bad ? "" : "\n");
        if (bad) printf(": %d bytes differ, first at 0x%03X\n", n, first);
    }
    return bad;
}

int main(void)
{
    for (uint32_t i = 0; i < sizeof ram; i++) ram[i] = (uint8_t)(i * 2654435761u >> 13);
    int fail = 0, n = 0;
    /* designed */
    fail += one("40 rows x 128 B pitch (wraps 1.25x: rows 32..39 overwrite 0..7)", 2, 64, 0, 16, 0, 0, 63, 39, 1); n++;
    fail += one("1024 rows, pitch 8 words (wraps 16x)", 2, 32, 0, 8, 0, 0, 31, 1023, 1); n++;
    fail += one("pitch 0: every row onto the same bytes (last row wins, odd parity)", 2, 16, 5, 0, 0, 0, 15, 6, 1); n++;
    fail += one("pitch 0, even row count", 2, 16, 5, 0, 0, 0, 15, 7, 1); n++;
    fail += one("rows overlap (pitch < row bytes)", 2, 64, 3, 4, 0, 0, 63, 300, 1); n++;
    fail += one("odd pitch 3 words, 2047 rows mod 1024", 1, 128, 100, 3, 8, 4, 70, 1000, 1); n++;
    fail += one("start near the top of TMEM (dst 0xFF8)", 2, 64, 511, 16, 0, 0, 63, 3, 1); n++;
    fail += one("32-bit, wraps the 2 KB half", 3, 32, 0, 16, 0, 0, 31, 40, 1); n++;
    fail += one("32-bit pitch 0", 3, 32, 7, 0, 0, 0, 31, 9, 1); n++;
    fail += one("4-bit", 0, 256, 64, 8, 0, 0, 255, 200, 1); n++;
    fail += one("no wrap (plain 32x32 16-bit)", 2, 32, 0, 8, 0, 0, 31, 31, 1); n++;
    /* seeded sweep */
    uint32_t s = 12345;
#define RND(m) ((s = s * 1103515245u + 12345u) >> 8) % (m)
    for (int i = 0; i < 4000; i++) {
        uint32_t siz = RND(4), tw = 8 + RND(512), tm = RND(512), line = RND(64);
        uint32_t uls = RND(64), ult = RND(64), lrs = uls + RND(siz == 3 ? 64 : 256), lrt = ult + RND(i % 10 == 0 ? 1024 : 80);
        fail += one("random", siz, tw, tm, line, uls & 0x3FF, ult & 0x3FF, lrs & 0x3FF, lrt & 0x3FF, 0); n++;
    }
    printf("%s test_tmem: LOADTILE == direct RDP write-order model on %d/%d cases (4 KB TMEM identical)\n",
           fail ? "FAIL" : "PASS", n - fail, n);
    return fail ? 1 : 0;
}

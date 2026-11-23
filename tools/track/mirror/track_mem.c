/*
 * track_mem — implementation of the RDRAM mirror used by the track code.
 *
 * Holds the pointer to the 8 MB image and a touched-page map. The accessors
 * abort with a message on an out-of-range address. trk_load_rdram reads a full
 * dump (optionally byte-swapped), trk_load_pages and trk_save_pages read and
 * write a file of selected pages.
 *
 * ROM: none (C helper)
 */
#include "track_mem.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static u8 *g_ram;
static u8  g_touch[TRK_RDRAM_SIZE >> 12];
static int g_track;

void trk_mem_attach(u8 *image) { g_ram = image; }
u8  *trk_mem_image(void) { return g_ram; }
void trk_mem_track_touches(int on) { g_track = on; if (on) memset(g_touch, 0, sizeof g_touch); }
int  trk_mem_page_touched(u32 p) { return p < sizeof g_touch ? g_touch[p] : 0; }

static u8 *at(u32 va, u32 n)
{
    u32 off = va - TRK_RDRAM_BASE;
    if (!g_ram || va < TRK_RDRAM_BASE || off + n > TRK_RDRAM_SIZE) {
        fprintf(stderr, "track_mem: out-of-range access 0x%08X (+%u)\n", va, n);
        abort();
    }
    if (g_track) { g_touch[off >> 12] = 1; g_touch[(off + n - 1) >> 12] = 1; }
    return g_ram + off;
}

u8  trk_r8(u32 va)  { return *at(va, 1); }
u16 trk_r16(u32 va) { u8 *p = at(va, 2); return (u16)((p[0] << 8) | p[1]); }
s16 trk_rs16(u32 va) { return (s16)trk_r16(va); }
u32 trk_r32(u32 va) { u8 *p = at(va, 4); return ((u32)p[0] << 24) | ((u32)p[1] << 16) | ((u32)p[2] << 8) | p[3]; }
f32 trk_rf(u32 va)  { u32 w = trk_r32(va); f32 f; memcpy(&f, &w, 4); return f; }
void trk_w8(u32 va, u8 v)   { *at(va, 1) = v; }
void trk_w16(u32 va, u16 v) { u8 *p = at(va, 2); p[0] = (u8)(v >> 8); p[1] = (u8)v; }
void trk_w32(u32 va, u32 v) { u8 *p = at(va, 4); p[0] = (u8)(v >> 24); p[1] = (u8)(v >> 16); p[2] = (u8)(v >> 8); p[3] = (u8)v; }
void trk_wf(u32 va, f32 v)  { u32 w; memcpy(&w, &v, 4); trk_w32(va, w); }

u8 *trk_load_rdram(const char *path, int deswap)
{
    FILE *f = fopen(path, "rb");
    if (!f) return NULL;
    u8 *m = malloc(TRK_RDRAM_SIZE);
    size_t n = m ? fread(m, 1, TRK_RDRAM_SIZE, f) : 0;
    fclose(f);
    if (n != TRK_RDRAM_SIZE) { free(m); return NULL; }
    if (deswap)
        for (u32 i = 0; i < TRK_RDRAM_SIZE; i += 4) {
            u8 t0 = m[i], t1 = m[i + 1];
            m[i] = m[i + 3]; m[i + 1] = m[i + 2]; m[i + 2] = t1; m[i + 3] = t0;
        }
    return m;
}

static u32 be32_of(const u8 *b)
{
    return ((u32)b[0] << 24) | ((u32)b[1] << 16) | ((u32)b[2] << 8) | b[3];
}

/* reads the pages of an open fixture (after its 12-byte header) into the zeroed image; 1 on success */
static int read_pages(FILE *f, u32 count, u8 *image)
{
    for (u32 i = 0; i < count; i++) {
        u8 a4[4];
        u32 va, off;

        if (fread(a4, 1, 4, f) != 4)
            return 0;
        va = be32_of(a4);
        off = va - TRK_RDRAM_BASE;
        if (va < TRK_RDRAM_BASE || off + 4096 > TRK_RDRAM_SIZE || (off & 4095))
            return 0;
        if (fread(image + off, 1, 4096, f) != 4096)
            return 0;
    }
    return 1;
}

/* page fixture: "TRKPAGE1" u32be count, then count x { u32be vaddr; u8[4096] } */
u8 *trk_load_pages(const char *path)
{
    FILE *f = fopen(path, "rb");
    char magic[8];
    u8 c4[4];
    u8 *m = NULL;

    if (!f) return NULL;
    if (fread(magic, 1, 8, f) == 8 && memcmp(magic, "TRKPAGE1", 8) == 0 && fread(c4, 1, 4, f) == 4) {
        m = calloc(1, TRK_RDRAM_SIZE);
        if (m && !read_pages(f, be32_of(c4), m)) {
            free(m);
            m = NULL;
        }
    }
    fclose(f);
    return m;
}

int trk_save_pages(const char *path, const u8 *image)
{
    FILE *f = fopen(path, "wb");
    if (!f) return -1;
    u32 count = 0;
    for (u32 p = 0; p < (TRK_RDRAM_SIZE >> 12); p++) count += g_touch[p] ? 1 : 0;
    u8 hdr[12] = {'T','R','K','P','A','G','E','1', (u8)(count >> 24), (u8)(count >> 16), (u8)(count >> 8), (u8)count};
    fwrite(hdr, 1, 12, f);
    for (u32 p = 0; p < (TRK_RDRAM_SIZE >> 12); p++) {
        if (!g_touch[p]) continue;
        u32 va = TRK_RDRAM_BASE + (p << 12);
        u8 a4[4] = {(u8)(va >> 24), (u8)(va >> 16), (u8)(va >> 8), (u8)va};
        fwrite(a4, 1, 4, f);
        fwrite(image + (p << 12), 1, 4096, f);
    }
    fclose(f);
    return (int)count;
}

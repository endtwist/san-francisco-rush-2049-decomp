/*
 * pi_map — the host layer's cartridge read.
 *
 * Every cartridge read of the host layer ends in gc_pi_read: the extracted files registered with gc_pi_map_file, then the resources manifest by name
 * (a loud miss for code that is not shipped), then, for development tools only, the ROM image they loaded. The destination is always a host
 * buffer (the PI DMA into the tools' image of the console's memory is core/test/rdram_mirror.c).
 *
 * ROM: none (C helper)
 */
#include "core.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ---- PI DMA ------------------------------------------------------------- */
#define GC_PI_MAX_REGIONS 256
typedef struct { u32 rom, size, fileOff; char* path; } PiRegion;
static PiRegion s_pi[GC_PI_MAX_REGIONS];
static int s_pi_n = 0;

int gc_pi_map_file(u32 romOff, u32 size, const char* path, u32 fileOff)
{
    if (s_pi_n >= GC_PI_MAX_REGIONS || !path) return -1;
    size_t n = strlen(path) + 1;
    char* p = (char*)malloc(n);
    if (!p) return -1;
    memcpy(p, path, n);
    s_pi[s_pi_n].rom = romOff;
    s_pi[s_pi_n].size = size;
    s_pi[s_pi_n].fileOff = fileOff;
    s_pi[s_pi_n].path = p;
    s_pi_n++;
    /* The folder a caller maps files from is the resources folder;
     * open its manifest so reads no mapped file covers resolve by name */
    if (!gc_res_is_open()) {
        const char* d = strstr(p, "/data/");
        if (d) {
            char dir[1024];
            size_t k = (size_t)(d - p);
            if (k < sizeof dir) { memcpy(dir, p, k); dir[k] = 0; gc_res_open(dir); }
        }
    }
    return 0;
}

void gc_pi_unmap_all(void)
{
    for (int i = 0; i < s_pi_n; i++) free(s_pi[i].path);
    s_pi_n = 0;
}

/* Every cartridge read of the host layer ends here: mapped files,
 * then the resources manifest by name, then — development tools only, when
 * they loaded one — the ROM image (counted, logged ROM-IMAGE). A range none
 * of them serves returns -1 and the caller aborts naming it. */
int gc_pi_read(u32 romOff, void* dst, u32 size)
{
    u8* out = (u8*)dst;
    const u32 rom0 = romOff, size0 = size;
    const char* served = "map";
    while (size) {
        /* (a) registered extracted-file regions (latest registration wins) */
        int hit = -1;
        for (int i = s_pi_n - 1; i >= 0; i--)
            if (romOff >= s_pi[i].rom && romOff - s_pi[i].rom < s_pi[i].size) { hit = i; break; }
        if (hit >= 0) {
            PiRegion* r = &s_pi[hit];
            u32 within = romOff - r->rom;
            u32 n = r->size - within;
            if (n > size) n = size;
            FILE* f = fopen(r->path, "rb");
            if (!f || fseek(f, r->fileOff + within, SEEK_SET) != 0 ||
                fread(out, 1, n, f) != n) {
                if (f) fclose(f);
                fprintf(stderr, "gamecore PI: cannot read %s for ROM 0x%X\n", r->path, romOff);
                return -1;
            }
            fclose(f);
            out += n; romOff += n; size -= n;
            continue;
        }
        /* (b) the resources manifest */
        if (!gc_res_is_open()) { const char* e = getenv("RUSH_RESOURCES"); if (e) gc_res_open(e); }
        if (gc_res_is_open()) {
            int rc = gc_res_cart_read(romOff, out, size);
            if (rc == 0) { served = "manifest"; size = 0; break; }
            if (rc == -3) {
                fprintf(stderr, "gamecore PI: cartridge 0x%06X+0x%X is code (text / ucode of a code image): "
                                "code is not shipped in the resources folder\n", romOff, size);
                gc_cart_log("pi-CODE", romOff, size, 0, "-");
                return -1;
            }
        }
        /* (c) a ROM image a development tool loaded (never the app) */
        const u8* rom = gc_rom_data();
        if (rom && romOff < gc_rom_size()) {
            u32 n = gc_rom_size() - romOff;
            if (n > size) n = size;
            for (int i = 0; i < s_pi_n; i++)
                if (s_pi[i].rom > romOff && s_pi[i].rom - romOff < n) n = s_pi[i].rom - romOff;
            memcpy(out, rom + romOff, n);
            gc_cart_log("ROM-IMAGE", romOff, n, 0, "rom-image");
            served = "rom-image+";
            out += n; romOff += n; size -= n;
            continue;
        }
        fprintf(stderr, "gamecore PI: cartridge 0x%06X+0x%X: no mapped file, no resources-manifest entry%s "
                        "\n", romOff, size, gc_res_is_open() ? "" : " (no resources folder open)");
        gc_cart_log("pi-MISSING", romOff, size, 0, "-");
        return -1;
    }
    gc_cart_log("pi", rom0, size0, 0, served);   /* dst column 0: a host buffer */
    return 0;
}

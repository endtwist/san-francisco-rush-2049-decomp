/* gamecore/boot/boot_res.c — the cartridge, as the single resources folder
 * serves it (docs/056 sec. 9, docs/072). Files are written once by
 * tools/playable/make_resources.py; nothing ROM-derived is compiled here:
 * every lookup goes through the game's own tables in the mirror.
 *
 *   data/boot.bin        power-on IPL3 copy (cartridge 0x1000, 1 MB) -> 0x80000400
 *   data/code_XXXXXX.bin code image inflate_rom(0xXXXXXX, dst) produces
 *   data/NNN.bin         resource id NNN as the loader 0x80097164 leaves it in
 *                        RDRAM (id -> ROM offset: the game's table 0x8011B5BC,
 *                        method: 0x80123564; read from the mirror)
 *
 * Raw cartridge reads (PI DMA of method-0 resources and of the boot image)
 * are served from the same files: a read of [rom, rom+n) is satisfied by the
 * raw resource (method 0) or the boot image that covers it. */
#include "boot.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static char g_dir[1024];
int boot_res_overlay;
u32 boot_res_overlay_rom;

#define T_ROM   0x8011B5BCu   /* resource ROM offsets (loader 0x80097164: lw s3,-0x4A44(0x8012)) */
#define T_SIZE  0x8002E580u   /* decoded sizes        (loader: lw s2,-0x1A80(0x8003)) */
#define T_METH  0x80123564u   /* method 0 raw / 1 LZSS / 2 DEFLATE (loader: lw v1,0x3564(0x8012)) */
#define OVL_A   0x8002B020u   /* front-end overlay ROM offset (boot data) */
#define OVL_B   0x8002B024u   /* battle-HUD overlay ROM offset */
#define MAX_ID  256

static int path_of(char *buf, size_t n, const char *name)
{
    return snprintf(buf, n, "%s/data/%s", g_dir, name) < (int)n ? 0 : -1;
}

static long file_into(const char *name, u32 dst, u32 maxlen, u32 off, u32 len)
{
    char p[1200];
    if (path_of(p, sizeof p, name)) return -1;
    FILE *f = fopen(p, "rb");
    if (!f) return -1;
    fseek(f, 0, SEEK_END);
    long sz = ftell(f);
    if (len == 0) len = (u32)(sz - (long)off);
    if ((long)off + (long)len > sz || (maxlen && len > maxlen)) { fclose(f); return -2; }
    fseek(f, (long)off, SEEK_SET);
    u8 *buf = (u8 *)malloc(len ? len : 1);
    if (fread(buf, 1, len, f) != len) { free(buf); fclose(f); return -1; }
    fclose(f);
    if (dst) memcpy(pp_p(dst, len), buf, len);
    free(buf);
    return (long)len;
}

static long file_size(const char *name)
{
    char p[1200];
    if (path_of(p, sizeof p, name)) return -1;
    FILE *f = fopen(p, "rb");
    if (!f) return -1;
    fseek(f, 0, SEEK_END);
    long sz = ftell(f);
    fclose(f);
    return sz;
}

int boot_res_open(const char *dir)
{
    snprintf(g_dir, sizeof g_dir, "%s", dir ? dir : ".");
    if (file_size("boot.bin") != 0x100000) {
        fprintf(stderr, "boot: %s/data/boot.bin missing or not 1 MB — run tools/playable/make_resources.py %s\n", g_dir, g_dir);
        return -1;
    }
    return 0;
}

/* power-on: the IPL3 copies cartridge 0x1000..0x101000 to 0x80000400 and
 * leaves the boot information words at 0x80000300 (values as every captured
 * dump has them: osTvType 1 NTSC, osRomBase 0xB0000000, osMemSize 8 MB with
 * the Expansion Pak; osResetType 0 cold, osCicId / osVersion 0 as the
 * emulator leaves them). RDRAM is otherwise zero (emulator power-on). */
int boot_res_power_on(void)
{
    gc_rdram_clear();
    if (file_into("boot.bin", 0x80000400u, 0, 0, 0x100000) != 0x100000) return -1;
    pp_st_u32(0x80000300u, 1);
    pp_st_u32(0x80000308u, 0xB0000000u);
    pp_st_u32(0x80000318u, 0x00800000u);
    return 0;
}

long boot_res_load_code(u32 rom, u32 dst)
{
    char name[64];
    snprintf(name, sizeof name, "code_%06X.bin", rom);
    long n = file_into(name, dst, 0, 0, 0);
    if (n > 0 && dst == 0x8038A400u) {
        boot_res_overlay_rom = rom;
        boot_res_overlay = rom == pp_ld_u32(OVL_A) ? 1 : rom == pp_ld_u32(OVL_B) ? 2 : 0;
    }
    if (n > 0) boot_stats.inflates++;
    return n;
}

static int id_of_rom(u32 rom)
{
    for (int id = 0; id < MAX_ID; id++) {
        char name[16];
        snprintf(name, sizeof name, "%03d.bin", id);
        if (pp_ld_u32(T_ROM + 4u * (u32)id) == rom && file_size(name) >= 0) return id;
    }
    return -1;
}

long boot_res_load_by_rom(u32 rom, u32 dst, u32 maxlen)
{
    int id = id_of_rom(rom);
    if (id < 0) return -1;
    char name[16];
    snprintf(name, sizeof name, "%03d.bin", id);
    long n = file_into(name, dst, maxlen, 0, 0);
    if (n > 0) boot_stats.res_loads++;
    return n;
}

/* compressed bytes the ROM's decoder reads for the resource at `rom`
 * (MANIFEST.txt column 7, written by make_resources.py), -1 if unknown */
long boot_res_consumed(u32 rom)
{
    int id = id_of_rom(rom);
    if (id < 0) return -1;
    char p[1200], line[512], want[16];
    if (path_of(p, sizeof p, "MANIFEST.txt")) return -1;
    FILE *f = fopen(p, "r");
    if (!f) return -1;
    snprintf(want, sizeof want, "%03d.bin\t", id);
    long r = -1;
    while (fgets(line, sizeof line, f)) {
        if (strncmp(line, want, strlen(want))) continue;
        char *c = line;
        for (int k = 0; k < 6 && c; k++) { c = strchr(c, '\t'); if (c) c++; }
        if (c && c[0] == '0' && c[1] == 'x') r = strtol(c, NULL, 16);
        break;
    }
    fclose(f);
    return r;
}

/* raw cartridge bytes [rom, rom+len) into the mirror at dst */
int boot_res_pi_read(u32 rom, u32 dst, u32 len)
{
    if (rom >= 0x1000u && rom + len <= 0x101000u)
        return file_into("boot.bin", dst, 0, rom - 0x1000u, len) == (long)len ? 0 : -1;
    for (int id = 0; id < MAX_ID; id++) {
        u32 r = pp_ld_u32(T_ROM + 4u * (u32)id), sz = pp_ld_u32(T_SIZE + 4u * (u32)id);
        if (pp_ld_u32(T_METH + 4u * (u32)id) != 0) continue;
        if (rom >= r && rom + len <= r + sz) {
            char name[16];
            snprintf(name, sizeof name, "%03d.bin", id);
            return file_into(name, dst, 0, rom - r, len) == (long)len ? 0 : -1;
        }
    }
    return -1;
}

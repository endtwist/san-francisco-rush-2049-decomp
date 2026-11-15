/* gamecore/boot/boot_res.c — the cartridge, as the single resources folder
 * serves it (docs/074; docs/056 sec. 9 "standalone, no ROM, no snapshots").
 *
 * Every cartridge access of the booted game resolves through the v2 manifest
 * <resources>/data/MANIFEST.txt (gamecore/core gc_res_*, written by the
 * development-only extractor tools/standalone/extract.py) to a NAMED file:
 *
 *   power-on (IPL3 copy of cartridge 0x1000..)  the boot segment's data sections
 *                                               (code/boot/<name>.bin) at their addresses
 *   inflate_rom 0x80006814 of a code image      the image's data sections
 *                                               (code/<image>/<name>.bin); its code ranges
 *                                               are zeroed (code is not shipped)
 *   inflate_rom / LZSS 0x80004AFC of a resource res/NNN_<label>.bin (decoded)
 *   PI DMA (osPiStartDma) / osPiReadIo          raw resources (e.g. the MusyX sample
 *                                               bank res/009) and boot data sections
 *
 * No ROM image is opened. A request the manifest does not serve is a LOUD
 * fatal naming the range (callers in boot_os.c / boot_spine.c). Nothing
 * ROM-derived is compiled here.
 *
 * Development builds that link the mipsi interpreter (tools/playable/run
 * --discover, tools/gate/standalone.sh --discover) execute unported ROM code
 * from the mirror and so need the code bytes: there (only), the code images
 * come from the ROM file ($GC_ROM / the repo's .z64) on top of the manifest
 * data, every such read logged ROM-IMAGE (docs/074 sec. 6). */
#include "boot.h"
#ifndef _WIN32
#include <dlfcn.h>
#endif
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <zlib.h>

int boot_res_overlay;
u32 boot_res_overlay_rom;

#define OVL_A   0x8002B020u   /* front-end overlay ROM offset (boot data) */
#define OVL_B   0x8002B024u   /* battle-HUD overlay ROM offset */

static int g_dev;             /* 1: an interpreter build (code images from the ROM file) */

/* the access log's "who": current N64 thread + running port (static buffer:
 * one game thread runs at a time) */
const char *(*boot_res_thread_name)(void);   /* set by boot_run (boot_os.c) */
static const char *who(void)
{
    static char buf[160];
    const PPPortInfo *p = pp_cur_port;
    const char *t = boot_res_thread_name ? boot_res_thread_name() : NULL;
    snprintf(buf, sizeof buf, "%s:%s", t ? t : "-", p && p->name ? p->name : "-");
    return buf;
}
static void ctx(void) { gc_cart_ctx(who()); }

int boot_res_open(const char *dir)
{
    int rc = gc_res_open(dir ? dir : ".");
    if (rc == -1) {
        fprintf(stderr, "boot: %s/data/MANIFEST.txt missing — run python3 tools/standalone/extract.py %s\n", dir, dir);
        return -1;
    }
    if (rc != 0) return -1;
    if (!gc_res_find(0x1000u, "segment")) {
        fprintf(stderr, "boot: %s/data/MANIFEST.txt has no boot segment entry\n", dir);
        return -1;
    }
    gc_guard_who = who;
    /* an interpreter build exports mipsi_call (static executables export their globals) */
#ifdef _WIN32
    g_dev = 0;   /* Windows builds never link the interpreter (mipsi) */
#else
    g_dev = dlsym(RTLD_DEFAULT, "mipsi_call") != NULL;
#endif
    if (g_dev) {
        if (gc_rom_load(NULL) != 0)
            gc_fatal("boot: interpreter build (mipsi linked): the development ROM file ($GC_ROM or %s) is needed for code images",
                     GC_ROM_DEFAULT_PATH);
        fprintf(stderr, "boot: DEVELOPMENT interpreter build: code images from the ROM file (logged ROM-IMAGE, docs/074)\n");
    }
    return 0;
}

/* load every `kind` section of `image` (relocated by dst - vram) */
static long load_sections(const char *image, u32 vram, u32 dst, const char *logkind)
{
    long total = 0;
    const GcResEntry *s;
    for (int k = 0; (s = gc_res_find_name(image, NULL, k)) != NULL; k++) {
        u32 at = s->vram - vram + dst;
        if (!strcmp(s->kind, "text") || !strcmp(s->kind, "ucode")) {
            pp_zero(at, s->size);                       /* code is not shipped */
        } else if (!strcmp(s->kind, "data") || !strcmp(s->kind, "ipl3")) {
            if (gc_res_read(s, 0, pp_p(at, s->size), s->size) != (long)s->size)
                gc_fatal("boot: resources file data/%s (%s data section at 0x%08X, 0x%X bytes) missing or short",
                         s->file, image, s->vram, s->size);
            ctx();
            gc_cart_log(logkind, s->rom, s->size, at, s->file);
            total += s->size;
        }
    }
    return total;
}

static void guard_sections(const char *image, u32 vram, u32 dst)
{
    const GcResEntry *s;
    for (int k = 0; (s = gc_res_find_name(image, NULL, k)) != NULL; k++)
        if (!strcmp(s->kind, "text") || !strcmp(s->kind, "ucode")) gc_guard_add(s->vram - vram + dst, s->size);
}

/* power-on: the IPL3 copies cartridge 0x1000..0x101000 to 0x80000400 and
 * leaves the boot information words at 0x80000300 (values as every captured
 * dump has them: osTvType 1 NTSC, osRomBase 0xB0000000, osMemSize 8 MB with
 * the Expansion Pak; osResetType 0 cold, osCicId / osVersion 0 as the
 * emulator leaves them). RDRAM is otherwise zero (emulator power-on).
 * Served: the boot segment's data sections. Not modelled (docs/074 sec. 4):
 * the code bytes, and the rest of the 1 MB copy past the segment, which the
 * entry 0x80000400 zeroes (boot bss 0x8002E8E0..0x80086A50) or the game
 * image overwrites (0x80086A50..) before anything runs. */
int boot_res_power_on(void)
{
    gc_rdram_clear();
    const GcResEntry *seg = gc_res_find(0x1000u, "segment");
    if (g_dev) {
        const u8 *rom = gc_rom_data();
        memcpy(pp_p(0x80000400u, 0x100000), rom + 0x1000, 0x100000);
        gc_cart_log("ROM-IMAGE", 0x1000, 0x100000, 0x80000400u, "ipl3 (development interpreter build)");
    } else {
        load_sections(seg->image, seg->vram, seg->vram, "ipl3");
        guard_sections(seg->image, seg->vram, seg->vram);
        if (gc_guard_enabled())
            fprintf(stderr, "boot: code guard on (RUSH_GUARD_CODE): %ld bytes of boot code protected\n", gc_guard_protected_bytes());
    }
    pp_st_u32(0x80000300u, 1);
    pp_st_u32(0x80000308u, 0xB0000000u);
    pp_st_u32(0x80000318u, 0x00800000u);
    return 0;
}

/* inflate_rom of a code image: its data sections at dst + (section - vram),
 * code ranges zeroed; returns the decoded image size (what the ROM's
 * inflate writes and returns), -1 if `rom` is not a code image */
long boot_res_load_code(u32 rom, u32 dst)
{
    const GcResEntry *im = gc_res_find(rom, "image");
    if (!im) return -1;
    gc_guard_remove_overlapping(dst, im->size);
    if (g_dev) {
        const u8 *r = gc_rom_data();
        z_stream z; memset(&z, 0, sizeof z);
        if (inflateInit2(&z, -15) != Z_OK) gc_fatal("boot: zlib");
        z.next_in = (Bytef *)(r + rom); z.avail_in = gc_rom_size() - rom;
        z.next_out = pp_p(dst, im->size); z.avail_out = im->size;
        int zr = inflate(&z, Z_FINISH);
        inflateEnd(&z);
        if (zr != Z_STREAM_END || z.total_out != im->size) gc_fatal("boot: inflate of code image 0x%06X failed", rom);
        gc_cart_log("ROM-IMAGE", rom, (u32)z.total_in, dst, "inflate (development interpreter build)");
    } else {
        load_sections(im->image, im->vram, dst, "inflate");
        guard_sections(im->image, im->vram, dst);
        if (gc_guard_enabled())
            fprintf(stderr, "boot: code guard: image %s at 0x%08X loaded, %ld bytes of code protected in total\n",
                    im->image, dst, gc_guard_protected_bytes());
    }
    if (dst == 0x8038A400u) {
        boot_res_overlay_rom = rom;
        boot_res_overlay = rom == pp_ld_u32(OVL_A) ? 1 : rom == pp_ld_u32(OVL_B) ? 2 : 0;
    }
    boot_stats.inflates++;
    return (long)im->size;
}

/* a decoded resource (raw / lzss / deflate) whose cartridge offset is rom */
static const GcResEntry *res_of(u32 rom)
{
    const GcResEntry *e = gc_res_find(rom, "deflate");
    if (!e) e = gc_res_find(rom, "lzss");
    if (!e) e = gc_res_find(rom, "raw");
    return e;
}

long boot_res_load_by_rom(u32 rom, u32 dst, u32 maxlen)
{
    const GcResEntry *e = res_of(rom);
    if (!e) return -1;
    long sz = gc_res_file_size(e);
    if (sz < 0 || (maxlen && (u32)sz > maxlen)) return -1;
    if (dst && gc_res_read(e, 0, pp_p(dst, (u32)sz), (u32)sz) != sz) return -1;
    ctx();
    gc_cart_log("res", rom, (u32)sz, dst, e->file);
    boot_stats.res_loads++;
    return sz;
}

/* compressed bytes the ROM's decoder reads for the resource at `rom`
 * (manifest column "consumed"), -1 if unknown */
long boot_res_consumed(u32 rom)
{
    const GcResEntry *e = res_of(rom);
    return e && e->consumed ? (long)e->consumed : -1;
}

/* raw cartridge bytes [rom, rom+len) into the mirror at dst: 0 ok, -1 no
 * manifest entry covers the range, -3 the range is code (not shipped) */
int boot_res_pi_read(u32 rom, u32 dst, u32 len)
{
    ctx();
    int rc = gc_res_cart_read(rom, pp_p(dst, len), len);
    if (rc != 0 && g_dev && rom < gc_rom_size() && len <= gc_rom_size() - rom) {
        memcpy(pp_p(dst, len), gc_rom_data() + rom, len);
        gc_cart_log("ROM-IMAGE", rom, len, dst, "pi (development interpreter build)");
        return 0;
    }
    gc_cart_log(rc == 0 ? "pi" : rc == -3 ? "pi-CODE" : "pi-MISSING", rom, len, dst, rc == 0 ? "manifest" : "-");
    return rc;
}

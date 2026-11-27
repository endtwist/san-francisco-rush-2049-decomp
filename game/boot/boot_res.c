/*
 * boot_res — the cartridge, as the single resources folder serves it.
 *
 * Every cartridge access of the booted game resolves through the manifest
 * <resources>/data/MANIFEST.txt (gc_res_* in core) to a named file. Power-on (the IPL3 copy of
 * cartridge 0x1000..) loads the boot segment's data sections (code/boot/<name>.bin) at their
 * addresses. inflate_rom 0x80006814 of a code image loads that image's data sections
 * (code/<image>/<name>.bin) and zeroes its code ranges (code is not shipped); of a resource
 * (and the LZSS decoder 0x80004AFC) it loads the decoded res/NNN_<label>.bin. PI DMA
 * (osPiStartDma) and osPiReadIo read raw resources (for example the MusyX sample bank res/009)
 * and boot data sections. No ROM image is opened. A request the manifest does not serve is a
 * loud fatal naming the range.
 *
 * ROM: none (C helper)
 */
#include "boot.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "native/nat_res.h"

int boot_res_overlay;
u32 boot_res_overlay_rom;
void (*boot_res_code_loaded_hook)(void);   /* HOST (boot.h): NULL in the game */

/* the overlay ROM offsets of the boot data: the front-end overlay (gViewportOffsetXExtra[5].word0) and the battle-HUD overlay (gViewportOffsetXExtra[5].word1) */
#define OVERLAY_A_ROM   (gViewportOffsetXExtra[5].word0)
#define OVERLAY_B_ROM   (gViewportOffsetXExtra[5].word1)

/* the access log's "who": the current N64 thread (static buffer: one game thread runs at a time) */
const char *(*boot_res_thread_name)(void);   /* set by boot_run (boot_os.c) */
static const char *who(void)
{
    static char buf[160];
    const char *t = boot_res_thread_name ? boot_res_thread_name() : NULL;
    snprintf(buf, sizeof buf, "%s", t ? t : "-");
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
    return 0;
}

/* Cartridge bytes [off, off+n) of the entry into the game's block `at` names (nat_res_write: the native state's view once it is attached; before, the
 * power-on image the state is imported from, which the boot sections are written into by N64 address, `put_res_boot`). */
static int put_res(const GcResEntry *e, u32 off, void *at, u32 n)
{
    u8 *tmp = malloc(n ? n : 1);
    long got = gc_res_read(e, off, tmp, n);
    if (got == (long)n)
        nat_res_write(at, tmp, n);
    free(tmp);
    return got == (long)n ? 0 : -1;
}

/* the boot sections at their N64 address `at`, before and after the switch (the image is the mirror until nat_boot_import; gc_write writes
 * whichever is the memory) */
static int put_res_boot(const GcResEntry *e, u32 off, u32 at, u32 n)
{
    u8 *tmp = malloc(n ? n : 1);
    long got = gc_res_read(e, off, tmp, n);
    if (got == (long)n) gc_write(at, tmp, n);
    free(tmp);
    return got == (long)n ? 0 : -1;
}

/* load every `kind` section of `image` (relocated by dst - vram) */
static long load_sections(const char *image, u32 vram, u32 dst, const char *logkind)
{
    long total = 0;
    const GcResEntry *s;
    for (int k = 0; (s = gc_res_find_name(image, NULL, k)) != NULL; k++) {
        u32 at = s->vram - vram + dst;
        if (!strcmp(s->kind, "text") || !strcmp(s->kind, "ucode")) {
            pp_shim_bzero(at, (s32)s->size);            /* code is not shipped */
        } else if (!strcmp(s->kind, "data") || !strcmp(s->kind, "ipl3")) {
            if (put_res_boot(s, 0, at, s->size) != 0)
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

u32 boot_res_mem_size = 0x00800000u;        /* boot.h */

/* power-on: the IPL3 copies cartridge 0x1000..0x101000 to 0x80000400 and
 * leaves the boot information words at 0x80000300 (values as every captured
 * dump has them: osTvType 1 NTSC, osRomBase 0xB0000000, osMemSize 8 MB with
 * the Expansion Pak; osResetType 0 cold, osCicId / osVersion 0 as the
 * emulator leaves them). RDRAM is otherwise zero (emulator power-on).
 * Served: the boot segment's data sections. Not modelled:
 * the code bytes, and the rest of the 1 MB copy past the segment, which the
 * entry 0x80000400 zeroes (boot bss 0x8002E8E0..0x80086A50) or the game
 * image overwrites (0x80086A50..) before anything runs. */
int boot_res_power_on(void)
{
    gc_rdram_clear();
    const GcResEntry *seg = gc_res_find(0x1000u, "segment");
    load_sections(seg->image, seg->vram, seg->vram, "ipl3");
    guard_sections(seg->image, seg->vram, seg->vram);
    if (gc_guard_enabled())
        fprintf(stderr, "boot: code guard on (RUSH_GUARD_CODE): %ld bytes of boot code protected\n", gc_guard_protected_bytes());
    /* The switch: the game's state is the native state of game/native. The image built above (the boot segment's data sections) is imported into it
     * once; from here on addresses go through the native state's address view and the mirror is only the residue (kernel objects, hardware words, heap
     * bytes that are no record, display lists). */
    pp_rt_init();
    nat_attach(gc_rdram, pp_scratch);
    nat_boot_import();
    /* the boot information words the IPL3 leaves: osTvType 1 (NTSC), osRomBase 0xB0000000, osMemSize 8 MB (4 MB for a console without the Expansion Pak:
     * boot_res_mem_size) */
    osTvType = 1;
    osRomBase = 0xB0000000u;
    osMemSize = boot_res_mem_size;
    nat_attach_enable();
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
    {
        load_sections(im->image, im->vram, dst, "inflate");
        guard_sections(im->image, im->vram, dst);
        if (gc_guard_enabled())
            fprintf(stderr, "boot: code guard: image %s at 0x%08X loaded, %ld bytes of code protected in total\n",
                    im->image, dst, gc_guard_protected_bytes());
    }
    if (dst == 0x8038A400u) {
        boot_res_overlay_rom = rom;
        boot_res_overlay = rom == OVERLAY_A_ROM ? 1 : rom == OVERLAY_B_ROM ? 2 : 0;
    }
    boot_stats.inflates++;
    if (boot_res_code_loaded_hook != NULL)
        boot_res_code_loaded_hook();
    return im->size;
}

/* a decoded resource (raw / lzss / deflate) whose cartridge offset is rom */
static const GcResEntry *res_of(u32 rom)
{
    const GcResEntry *e = gc_res_find(rom, "deflate");
    if (!e) e = gc_res_find(rom, "lzss");
    if (!e) e = gc_res_find(rom, "raw");
    return e;
}

/* the manifest entry of the resource at `rom` and its decoded size, -1 when there is none or it is longer than a non-zero `maxlen` */
static long res_entry_size(u32 rom, u32 maxlen, const GcResEntry **entry)
{
    const GcResEntry *e = res_of(rom);
    if (!e) return -1;
    long sz = gc_res_file_size(e);
    if (sz < 0 || (maxlen && (u32)sz > maxlen)) return -1;
    *entry = e;
    return sz;
}

static void res_loaded(const GcResEntry *e, u32 rom, long sz, u32 at)
{
    ctx();
    gc_cart_log("res", rom, (u32)sz, at, e->file);
    boot_stats.res_loads++;
}

/* The decoded resource whose cartridge offset is `rom`, into the host buffer `dst` (NULL: only its size is returned); its size, or -1. */
long boot_res_load_by_rom(u32 rom, void *dst, u32 maxlen)
{
    const GcResEntry *e;
    long sz = res_entry_size(rom, maxlen, &e);
    if (sz < 0) return -1;
    if (dst && gc_res_read(e, 0, dst, (u32)sz) != sz) return -1;
    res_loaded(e, rom, sz, 0);
    return sz;
}

/* the core's name for the cartridge read (game/core/os_shim.c defines it for the programs that link the host core's kernel) */
__attribute__((weak)) int gc_pi_read(u32 romOff, void *dst, u32 size) { return boot_res_pi_read(romOff, dst, size); }

/* The same into the game's memory block that `dst` names (NULL: only the size). */
long boot_res_load_by_rom_n64(u32 rom, void *dst, u32 maxlen)
{
    const GcResEntry *e;
    long sz = res_entry_size(rom, maxlen, &e);
    if (sz < 0) return -1;
    if (dst && put_res(e, 0, dst, (u32)sz) != 0) return -1;
    res_loaded(e, rom, sz, dst ? nat_res_log_addr(dst) : 0);
    return sz;
}

/* compressed bytes the ROM's decoder reads for the resource at `rom`
 * (manifest column "consumed"), -1 if unknown */
long boot_res_consumed(u32 rom)
{
    const GcResEntry *e = res_of(rom);
    return e && e->consumed ? (long)e->consumed : -1;
}

static int pi_read_logged(u32 rom, void *buf, u32 len, u32 at)
{
    int rc;
    ctx();
    rc = gc_res_cart_read(rom, buf, len);
    gc_cart_log(rc == 0 ? "pi" : rc == -3 ? "pi-CODE" : "pi-MISSING", rom, len, at, rc == 0 ? "manifest" : "-");
    return rc;
}

/* raw cartridge bytes [rom, rom+len) into the host buffer `dst`: 0 ok, -1 no manifest entry covers the range, -3 the range is code (not shipped) */
int boot_res_pi_read(u32 rom, void *dst, u32 len)
{
    return pi_read_logged(rom, dst, len, 0);
}

/* The same into the game's memory block that `dst` names: the bytes are read into a buffer and written through the game's memory view
 * (before the state is attached: into the mirror). */
int boot_res_pi_read_n64(u32 rom, void *dst, u32 len)
{
    u8 *bounce = malloc(len ? len : 1);
    int rc = pi_read_logged(rom, bounce, len, nat_res_log_addr(dst));
    if (rc == 0)
        nat_res_write(dst, bounce, len);
    free(bounce);
    return rc;
}

/*
 * rdram_mirror — the 8 MB big-endian RDRAM mirror of the test and export tools (not part of the game).
 *
 * The game's state is the native state of game/native; nothing in the production library reads or writes memory by N64 address. The tests,
 * the per-function harness, the oracles and the dump tools still work on an image of the console's memory: this module is that image, with
 * typed accessors that take KSEG0, KSEG1 or physical addresses (phys = addr & 0x1FFFFFFF; an out-of-range access aborts with a message),
 * the loading of mupen64plus dumps (written word-swapped) and of fixture slices, the code guard over the image's code pages, the PI DMA into
 * the image and the libultra host-pointer / N64-address conversions over it.
 *
 * ROM: none (C helper)
 */
#ifndef GAMECORE_RDRAM_MIRROR_H
#define GAMECORE_RDRAM_MIRROR_H

#include "../core.h"

/* A tree from before the split (the diffcheck reference tree, ref-<rev>) has all of this in its core.h: the harness then takes that one. */
#ifndef GC_RDRAM_SIZE

#ifdef __cplusplus
extern "C" {
#endif

/* ---- the image ------------------------------------------------------------- */
#define GC_RDRAM_SIZE  0x800000u      /* 8 MB (expansion pak) */
#define GC_PHYS(addr)  ((u32)(addr) & 0x1FFFFFFFu)
#define GC_KSEG0(phys) ((u32)(phys) | 0x80000000u)

/* Big-endian byte image of N64 RDRAM. Allocated (zeroed) by gc_rdram_init(); every accessor calls it lazily. */
extern u8* gc_rdram;

int  gc_rdram_init(void);             /* 0 ok; idempotent */
void gc_rdram_clear(void);            /* zero the whole image */

/* An address view a tool installs over the image (the native state's export view, tools/native/harness): when set, every typed accessor
 * goes through it. NULL (the default): the image is the memory. */
typedef struct GcMemOps {
    u8  (*r8)(u32 a);
    u16 (*r16)(u32 a);
    u32 (*r32)(u32 a);
    void (*w8)(u32 a, u8 v);
    void (*w16)(u32 a, u16 v);
    void (*w32)(u32 a, u32 v);
    void (*read)(u32 a, void *dst, u32 n);
    void (*write)(u32 a, const void *src, u32 n);
    void (*zero)(u32 a, u32 n);
    void (*copy)(u32 d, u32 s, u32 n);
} GcMemOps;
extern const GcMemOps *gc_mem_ops;

/* Host pointer to the image byte at `addr` with `len` bytes in range (aborts otherwise). Data is BIG-ENDIAN. */
u8*  gc_ptr(u32 addr, u32 len);
int  gc_addr_valid(u32 addr, u32 len); /* 1 if [addr,addr+len) in the image */

u8   gc_r8 (u32 addr);
u16  gc_r16(u32 addr);
u32  gc_r32(u32 addr);
u64  gc_r64(u32 addr);
s8   gc_rs8 (u32 addr);
s16  gc_rs16(u32 addr);
s32  gc_rs32(u32 addr);
f32  gc_rf32(u32 addr);
void gc_w8 (u32 addr, u8  v);
void gc_w16(u32 addr, u16 v);
void gc_w32(u32 addr, u32 v);
void gc_w64(u32 addr, u64 v);
void gc_wf32(u32 addr, f32 v);
void gc_read (u32 addr, void* dst, u32 len);        /* raw bytes out   */
void gc_write(u32 addr, const void* src, u32 len);  /* raw bytes in    */
/* Copy `count` big-endian 32-bit words to host-endian u32/f32 array. */
void gc_read_words(u32 addr, u32* dst, u32 count);
void gc_read_f32s (u32 addr, f32* dst, u32 count);

/* ---- dump loading ------------------------------------------------------------ */
/* Reverse every 4-byte word in place (mupen64plus dump quirk, A.2 rule 3). `len` must be a multiple of 4. Applying it twice is the identity. */
void gc_deswap_words(void* buf, size_t len);

/* Dump byte order. Raw mupen64plus dumps are word-swapped, but several dumps in /tmp/m64ctl were saved ALREADY de-swapped (names *_true.bin,
 * *_ds.bin). GC_DUMP_AUTO detects the order from the boot entry word at phys 0x400, which equals ROM[0x1000] = 0x3C088003 (`lui t0,0x8003`). */
#ifndef GC_DUMP_RACE_PATH   /* a core.h from before the mirror split (the perturb reference tree's) declares the mirror itself: its enum and GcSlice stand */
#define GC_MIRROR_OWN_TYPES 1
enum { GC_DUMP_AUTO = 0, GC_DUMP_SWAPPED = 1, GC_DUMP_BIGENDIAN = 2 };
#endif
#define GC_BOOT_ENTRY_WORD 0x3C088003u
/* Classify a dump file: returns GC_DUMP_SWAPPED / GC_DUMP_BIGENDIAN, or -1 if unreadable / unrecognised (e.g. a partial slice). */
int  gc_dump_detect(const char* path);
/* Load a full dump (<= 8 MB) into the image at physical 0. mode GC_DUMP_AUTO falls back to SWAPPED (with a warning) if undetectable.
 * Returns bytes loaded, or -1 (message on stderr). */
long gc_rdram_load_dump_ex(const char* path, int mode);
long gc_rdram_load_dump(const char* path);   /* == _ex(path, GC_DUMP_AUTO) */
/* Load raw bytes into the image at `addr`. If `wordswapped` is nonzero the file is de-swapped first (then `addr` and file size must be
 * 4-aligned). Returns bytes or -1. */
long gc_rdram_load_file(const char* path, u32 addr, int wordswapped);
/* Read [addr, addr+len) of a full dump file into `dst` as big-endian bytes without touching the image (byte order per `mode`, AUTO
 * allowed). Returns 0 ok / -1. */
int  gc_dump_read_slice_ex(const char* path, int mode, u32 addr, void* dst, u32 len);
int  gc_dump_read_slice(const char* path, u32 addr, void* dst, u32 len); /* AUTO */
/* Save an image range as big-endian bytes (for making fixtures). */
int  gc_rdram_save_slice(const char* path, u32 addr, u32 len);

/* Fixture slice files ("GCFX"): small de-swapped excerpts of the image that can be committed under <subsystem>/fixtures/. Format
 * (big-endian): "GCFX" u32 version(=1) u32 count, then count x { u32 addr, u32 len, len bytes }, then u32 0x454E4421 ("END!").
 * gc_fixture_load() clears nothing: it writes every slice into the image and returns the slice count (or -1). gc_fixture_save() writes the
 * listed image ranges. */
#ifdef GC_MIRROR_OWN_TYPES
typedef struct { u32 addr, len; } GcSlice;
#endif
int  gc_fixture_load(const char* path);
int  gc_fixture_save(const char* path, const GcSlice* slices, int count);

/* Well-known ground-truth dumps (absolute; may be missing -> tests SKIP). */
#define GC_DUMP_RACE_PATH      "/tmp/m64ctl/rdram_race2_true.bin"
#define GC_DUMP_CARSELECT_PATH "/tmp/m64ctl/rdram_carselect_ds.bin"

/* Segment link addresses (rom_symbols.json). The "rom" fields in that file exceed the 12 MB ROM: main/ovl* are stored compressed, so there
 * is NO linear vram->rom mapping; main-segment data comes from a dump. */
#define GC_BOOT_VRAM 0x80000400u
#define GC_MAIN_VRAM 0x80086A50u
#define GC_OVL_VRAM  0x8038A400u   /* ovl1 (front-end) and ovl2 (battle HUD) */

/* ---- PI DMA into the image and the address conversions ------------------------- */
/* Copies the cartridge range (gc_pi_read) to the image at `vAddr`. */
int  gc_pi_dma_to_rdram(u32 romOff, u32 vAddr, u32 size);
/* Host pointer -> N64 physical: valid for pointers into gc_rdram only. */
u32  osVirtualToPhysical(void* p);
/* N64 address -> host pointer into the image (len unchecked: 1 byte). */
void* osPhysicalToVirtual(u32 addr);

/* ---- the code guard ------------------------------------------------------------ */
/* $RUSH_GUARD_CODE=1 (development check): the image is page-aligned and every whole page inside a code range (text / ucode of the loaded
 * images) is mprotect'ed PROT_NONE. Any read or write of it stops the process with the N64 address and gc_guard_who(). */
int  gc_guard_enabled(void);
void gc_guard_add(u32 addr, u32 len);
void gc_guard_remove_overlapping(u32 addr, u32 len);
long gc_guard_protected_bytes(void);
extern const char* (*gc_guard_who)(void);

#ifdef __cplusplus
}
#endif
#endif /* GC_RDRAM_SIZE: the core.h of a tree from before the split */
#endif /* GAMECORE_RDRAM_MIRROR_H */

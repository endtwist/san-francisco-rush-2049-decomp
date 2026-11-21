/*
 * core — host platform layer shared by the port: RDRAM mirror, dumps, ROM image, os shims.
 *
 * Declares, in order: (1) libultra-compatible types (u8..f64, Vec3f); (2) the 8 MB RDRAM
 * mirror, stored big-endian exactly as N64 memory, with typed accessors that take KSEG0,
 * KSEG1 or physical addresses (phys = addr & 0x1FFFFFFF; an out-of-range access aborts
 * with a message); (3) loading of RDRAM dumps, which mupen64plus writes word-swapped;
 * (4) read-only access to the big-endian ROM image; (5) minimal libultra os* shims:
 * message queues, VI retrace tick, event messages and PI DMA backed by files; (6) loud
 * stubs (GC_STUB) and small test helpers (GC_CHECK*); (7) the resources folder: its
 * manifest, the cartridge read log and the optional code-page guard.
 * The names are stable; add to them, do not rename. C11, no host UI headers.
 *
 * ROM: none (C helper)
 */
#ifndef GAMECORE_CORE_H
#define GAMECORE_CORE_H

#include <stddef.h>
#include <stdint.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ---- 1. common types --------------------------------------------------- */
/* Guarded so subsystem headers that already typedef these (car_physics.h
 * pattern) can coexist: define GC_TYPES_DEFINED before including, or include
 * core.h first. Identical typedef redeclaration is legal in C11. */
typedef uint8_t  u8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef uint64_t u64;
typedef int8_t   s8;
typedef int16_t  s16;
typedef int32_t  s32;
typedef int64_t  s64;
typedef float    f32;
typedef double   f64;

typedef struct { f32 x, y, z; } Vec3f;

#define GC_ARRAY_COUNT(a) (sizeof(a) / sizeof((a)[0]))
/* byte-exact ROM struct layout check (A.2 rule 4) */
#define GC_ASSERT_OFFSET(type, field, off) \
    _Static_assert(offsetof(type, field) == (off), #type "." #field " offset")
#define GC_ASSERT_SIZE(type, sz) \
    _Static_assert(sizeof(type) == (sz), "sizeof(" #type ")")

/* ---- 2. RDRAM mirror ---------------------------------------------------- */
#define GC_RDRAM_SIZE  0x800000u      /* 8 MB (expansion pak) */
#define GC_PHYS(addr)  ((u32)(addr) & 0x1FFFFFFFu)
#define GC_KSEG0(phys) ((u32)(phys) | 0x80000000u)

/* The mirror. Big-endian byte image of N64 RDRAM. Allocated (zeroed) by
 * gc_rdram_init(); every accessor calls it lazily, so explicit init is
 * optional. */
extern u8* gc_rdram;

int  gc_rdram_init(void);             /* 0 ok; idempotent */
void gc_rdram_clear(void);            /* zero the whole mirror */
void gc_rdram_free(void);

/* The switch (game/native/native_ser.c, "live memory view"): when the native state is the game's memory, gc_mem_ops points at its address view
 * and every typed accessor below (and pp_ld_* / pp_st_* of runtime/pp_rt.h) goes through it: an address is read from the member or object of the
 * native state that holds it, else from the mirror (the residue). NULL (the default): the mirror is the memory. */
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

/* Host pointer to the mirror byte at `addr` with `len` bytes in range
 * (aborts otherwise). Data is BIG-ENDIAN: use the typed accessors or the
 * gc_be* helpers to interpret it. */
u8*  gc_ptr(u32 addr, u32 len);
int  gc_addr_valid(u32 addr, u32 len); /* 1 if [addr,addr+len) in mirror */

u8   gc_r8 (u32 addr);
u16  gc_r16(u32 addr);
u32  gc_r32(u32 addr);
u64  gc_r64(u32 addr);
s8   gc_rs8 (u32 addr);
s16  gc_rs16(u32 addr);
s32  gc_rs32(u32 addr);
f32  gc_rf32(u32 addr);
f64  gc_rf64(u32 addr);
void gc_w8 (u32 addr, u8  v);
void gc_w16(u32 addr, u16 v);
void gc_w32(u32 addr, u32 v);
void gc_w64(u32 addr, u64 v);
void gc_wf32(u32 addr, f32 v);
void gc_wf64(u32 addr, f64 v);
void gc_read (u32 addr, void* dst, u32 len);        /* raw bytes out   */
void gc_write(u32 addr, const void* src, u32 len);  /* raw bytes in    */
/* Copy `count` big-endian 32-bit words to host-endian u32/f32 array. */
void gc_read_words(u32 addr, u32* dst, u32 count);
void gc_read_f32s (u32 addr, f32* dst, u32 count);

/* Big-endian helpers for arbitrary buffers (ROM images, fixtures). */
static inline u16 gc_be16(const void* p) { const u8* b = (const u8*)p;
    return (u16)((b[0] << 8) | b[1]); }
static inline u32 gc_be32(const void* p) { const u8* b = (const u8*)p;
    return ((u32)b[0] << 24) | ((u32)b[1] << 16) | ((u32)b[2] << 8) | b[3]; }
static inline f32 gc_bef32(const void* p) { u32 u = gc_be32(p); f32 f;
    memcpy(&f, &u, 4); return f; }
static inline void gc_put_be32(void* p, u32 v) { u8* b = (u8*)p;
    b[0] = (u8)(v >> 24); b[1] = (u8)(v >> 16); b[2] = (u8)(v >> 8); b[3] = (u8)v; }
static inline f32 gc_f32_from_bits(u32 u) { f32 f; memcpy(&f, &u, 4); return f; }
static inline u32 gc_bits_from_f32(f32 f) { u32 u; memcpy(&u, &f, 4); return u; }

/* ---- 3. dump loading ---------------------------------------------------- */
/* Reverse every 4-byte word in place (mupen64plus dump quirk, A.2 rule 3).
 * `len` must be a multiple of 4. Applying it twice is the identity. */
void gc_deswap_words(void* buf, size_t len);

/* Dump byte order. Raw mupen64plus dumps are word-swapped, but several
 * dumps in /tmp/m64ctl were saved ALREADY de-swapped (names *_true.bin,
 * *_ds.bin). GC_DUMP_AUTO detects the order from the boot entry word at
 * phys 0x400, which equals ROM[0x1000] = 0x3C088003 (`lui t0,0x8003`,
 * verified against the ROM). */
enum { GC_DUMP_AUTO = 0, GC_DUMP_SWAPPED = 1, GC_DUMP_BIGENDIAN = 2 };
#define GC_BOOT_ENTRY_WORD 0x3C088003u
/* Classify a dump file: returns GC_DUMP_SWAPPED / GC_DUMP_BIGENDIAN, or -1
 * if unreadable / unrecognised (e.g. a partial slice). */
int  gc_dump_detect(const char* path);
/* Load a full RDRAM dump (<= 8 MB) into the mirror at physical 0.
 * mode GC_DUMP_AUTO falls back to SWAPPED (with a warning) if undetectable.
 * Returns bytes loaded, or -1 (message on stderr). */
long gc_rdram_load_dump_ex(const char* path, int mode);
long gc_rdram_load_dump(const char* path);   /* == _ex(path, GC_DUMP_AUTO) */
/* Load raw bytes into the mirror at `addr`. If `wordswapped` is nonzero the
 * file is de-swapped first (then `addr` and file size must be 4-aligned).
 * Returns bytes or -1. */
long gc_rdram_load_file(const char* path, u32 addr, int wordswapped);
/* Read [addr, addr+len) of a full dump file into `dst` as big-endian bytes
 * without touching the mirror (byte order per `mode`, AUTO allowed).
 * Returns 0 ok / -1. */
int  gc_dump_read_slice_ex(const char* path, int mode, u32 addr, void* dst, u32 len);
int  gc_dump_read_slice(const char* path, u32 addr, void* dst, u32 len); /* AUTO */
/* Save a mirror range as big-endian bytes (for making fixtures). */
int  gc_rdram_save_slice(const char* path, u32 addr, u32 len);

/* Fixture slice files ("GCFX"): small de-swapped RDRAM excerpts that can be
 * committed under <subsystem>/fixtures/. Format (big-endian):
 *   "GCFX" u32 version(=1) u32 count, then count x { u32 addr, u32 len,
 *   len bytes (big-endian RDRAM content) }, then u32 0x454E4421 ("END!").
 * gc_fixture_load() clears nothing: it writes every slice into the mirror
 * and returns the slice count (or -1). gc_fixture_save() writes the listed
 * mirror ranges. */
typedef struct { u32 addr, len; } GcSlice;
int  gc_fixture_load(const char* path);
int  gc_fixture_save(const char* path, const GcSlice* slices, int count);

/* Well-known ground-truth files (absolute; may be missing -> tests SKIP). */
#define GC_ROM_DEFAULT_PATH \
    "/Users/joshuagross/Source/rush-2149/San Francisco Rush 2049 (USA).z64"
#define GC_DUMP_RACE_PATH      "/tmp/m64ctl/rdram_race2_true.bin"
#define GC_DUMP_CARSELECT_PATH "/tmp/m64ctl/rdram_carselect_ds.bin"
int  gc_file_exists(const char* path);

/* ---- 4. ROM image (read-only) ------------------------------------------- */
#define GC_ROM_SIZE 0xC00000u
/* Load the .z64 (big-endian). path NULL -> $GC_ROM or GC_ROM_DEFAULT_PATH.
 * Returns 0 ok, -1 missing/bad. */
int  gc_rom_load(const char* path);
const u8* gc_rom_data(void);          /* NULL if not loaded */
u32  gc_rom_size(void);
u8   gc_rom_r8 (u32 off);
u16  gc_rom_r16(u32 off);
u32  gc_rom_r32(u32 off);
f32  gc_rom_rf32(u32 off);
/* Segment vram bases (rom_symbols.json). NOTE: the "rom" fields in that
 * file (0x1000000 etc.) exceed the 12 MB ROM — main/ovl* are stored
 * compressed (inflate_rom) so there is NO linear vram->rom mapping. Read
 * main-segment data from an RDRAM dump instead. */
#define GC_BOOT_VRAM 0x80000400u
#define GC_MAIN_VRAM 0x80086A50u
#define GC_OVL_VRAM  0x8038A400u   /* ovl1 (front-end) and ovl2 (battle HUD) */

/* ---- 5. libultra os* shims ---------------------------------------------- */
/* Host-side replacements (single-threaded, cooperative): queues never block —
 * OS_MESG_BLOCK on an empty receive / full send returns -1 and logs once,
 * because there is no other thread to wake it. Layouts are host structs,
 * NOT the N64 byte layout (do not overlay them on RDRAM). */
typedef void* OSMesg;
typedef s32   OSPri;
typedef s32   OSId;
typedef u32   OSEvent;
typedef u64   OSTime;

#ifndef NAT_PLATFORM_TYPES              /* game/native/nat_platform.h defines the same two types first when it is included first */
struct OSThread;
typedef struct OSMesgQueue {
    struct OSThread* mtqueue;   /* receivers blocked on the queue (the host layer never blocks: always NULL) */
    struct OSThread* fullqueue; /* senders blocked on the queue (always NULL here) */
    s32     validCount;   /* messages queued     */
    s32     first;        /* index of oldest     */
    s32     msgCount;     /* capacity            */
    OSMesg* msg;          /* caller-owned buffer */
} OSMesgQueue;
#endif

#define OS_MESG_NOBLOCK 0
#define OS_MESG_BLOCK   1
/* libultra event ids (os.h numbering) */
#define OS_EVENT_SW1      0
#define OS_EVENT_SW2      1
#define OS_EVENT_CART     2
#define OS_EVENT_COUNTER  3
#define OS_EVENT_SP       4
#define OS_EVENT_SI       5
#define OS_EVENT_AI       6
#define OS_EVENT_VI       7
#define OS_EVENT_PI       8
#define OS_EVENT_DP       9
#define OS_EVENT_CPU_BREAK 10
#define OS_EVENT_SP_BREAK 11
#define OS_EVENT_FAULT    12
#define OS_EVENT_THREADSTATUS 13
#define OS_EVENT_PRENMI   14
#define OS_NUM_EVENTS     15

void osCreateMesgQueue(OSMesgQueue* mq, OSMesg* msg, s32 count);
s32  osSendMesg(OSMesgQueue* mq, OSMesg msg, s32 flag);
s32  osJamMesg(OSMesgQueue* mq, OSMesg msg, s32 flag);
s32  osRecvMesg(OSMesgQueue* mq, OSMesg* msg, s32 flag);
#define MQ_GET_COUNT(mq)   ((mq)->validCount)
#define MQ_IS_EMPTY(mq)    (MQ_GET_COUNT(mq) == 0)
#define MQ_IS_FULL(mq)     (MQ_GET_COUNT(mq) >= (mq)->msgCount)

void osSetEventMesg(OSEvent e, OSMesgQueue* mq, OSMesg m);
/* Deliver event `e` to the queue registered with osSetEventMesg (if any). */
void gc_post_event(OSEvent e);

/* VI: osViSetEvent registers a queue+msg posted every `retraceCount`
 * retraces. The host shell calls gc_vi_retrace() once per 60 Hz field
 * (NTSC). gc_vi_count() = retraces since start. */
void osViSetEvent(OSMesgQueue* mq, OSMesg m, u32 retraceCount);
void gc_vi_retrace(void);
u32  gc_vi_count(void);
#define GC_VI_HZ 60u

/* CPU count register: 46.875 MHz (93.75 MHz / 2), driven from VI ticks so
 * the virtual clock is deterministic (count = retraces * 781250). */
#define GC_COUNT_HZ 46875000u
u32    osGetCount(void);
OSTime osGetTime(void);

/* PI DMA. The N64 copies ROM[devAddr..+size) to RDRAM[vAddr]. Here the
 * source is resolved, in order, through:
 *   (a) regions registered with gc_pi_map_file() (extracted asset files),
 *   (b) the resources manifest (gc_res_cart_read; opened by gc_res_open, else
 *       from $RUSH_RESOURCES or the folder of the first gc_pi_map_file path),
 *   (c) the ROM image, ONLY if a development tool called gc_rom_load()
 *       (counted: gc_rom_image_reads, logged ROM-IMAGE; never in the app).
 * Unresolved ranges abort loudly (the range is named). Completion message is posted to mq
 * immediately (DMA is synchronous on the host). */
#ifndef NAT_PLATFORM_TYPES
typedef struct OSIoMesgHdr { u16 type; u8 pri; u8 status; OSMesgQueue* retQueue; } OSIoMesgHdr;
typedef struct OSIoMesg {
    OSIoMesgHdr hdr;
    void*  dramAddr;  /* host pointer (into gc_rdram or elsewhere) */
    u32    devAddr;   /* ROM offset */
    u32    size;
    void*  piHandle;
} OSIoMesg;
#endif
#define OS_READ  0
#define OS_WRITE 1

/* Register: ROM bytes [romOff, romOff+size) are the contents of `path`
 * starting at file offset `fileOff`. Returns 0 ok / -1. Max 256 regions. */
int  gc_pi_map_file(u32 romOff, u32 size, const char* path, u32 fileOff);
void gc_pi_unmap_all(void);
/* Host-side DMA into the mirror: copies ROM range to RDRAM addr `vAddr`. */
int  gc_pi_dma_to_rdram(u32 romOff, u32 vAddr, u32 size);
/* Host-side DMA into an arbitrary host buffer. */
int  gc_pi_read(u32 romOff, void* dst, u32 size);
s32  osPiStartDma(OSIoMesg* mb, s32 pri, s32 direction, u32 devAddr,
                  void* vAddr, u32 nbytes, OSMesgQueue* mq);
/* Cache ops are no-ops on the host. */
#ifndef NAT_PLATFORM_H                  /* nat_platform.h has them inline */
void osInvalDCache(void* p, s32 len);
void osInvalICache(void* p, s32 len);
void osWritebackDCache(void* p, s32 len);
#endif
void osWritebackDCacheAll(void);
/* Host pointer -> N64 physical: valid for pointers into gc_rdram only. */
u32  osVirtualToPhysical(void* p);
/* N64 address -> host pointer into the mirror (len unchecked: 1 byte). */
void* osPhysicalToVirtual(u32 addr);

/* ---- 6. stubs + test helpers -------------------------------------------- */
/* Usage: GC_STUB("0x8009DC50 track collision not decompiled");
 * Prints "STUB: <file>:<line> <why>" to stderr the first time it executes and
 * counts EVERY execution: per-site totals are cumulative for
 * the process (nothing resets them); gc_stub_frame_mark() starts a per-frame
 * window that gc_stub_frame_total() / GcStubSite.count - .mark report. */
typedef struct GcStubSite {
    const char* file; int line; const char* why;
    long count;                 /* cumulative executions */
    long mark;                  /* count at the last gc_stub_frame_mark() */
    struct GcStubSite* next;    /* registration order (first hit first) */
} GcStubSite;
void gc_stub_note(const char* file, int line, const char* why);
void gc_stub_hit(GcStubSite* site, const char* file, int line, const char* why);
const GcStubSite* gc_stub_sites(void);   /* list head, first-hit order */
long gc_stub_total(void);                /* cumulative executions, all sites */
void gc_stub_frame_mark(void);
long gc_stub_frame_total(void);          /* executions since the last mark */
#define GC_STUB(why) do { static GcStubSite gc__site_; gc_stub_hit(&gc__site_, __FILE__, __LINE__, (why)); } while (0)

/* Fatal error with message (used by accessors for out-of-range addrs). */
void gc_fatal(const char* fmt, ...)
#if defined(__GNUC__) || defined(__clang__)
    __attribute__((noreturn, format(printf, 1, 2)))
#endif
    ;

/* Test helpers: count failures in gc_test_failures; tests return
 * gc_test_failures ? 1 : 0 from main. */
extern int gc_test_failures;
extern int gc_test_checks;
int gc_check_impl(int ok, const char* what, const char* file, int line);
int gc_check_f32_impl(f32 got, f32 want, f32 tol, const char* what,
                      const char* file, int line);
int gc_check_u32_impl(u32 got, u32 want, const char* what,
                      const char* file, int line);
#define GC_CHECK(cond, what)          gc_check_impl(!!(cond), (what), __FILE__, __LINE__)
#define GC_CHECK_F32(g, w, tol, what) gc_check_f32_impl((g), (w), (tol), (what), __FILE__, __LINE__)
#define GC_CHECK_U32(g, w, what)      gc_check_u32_impl((g), (w), (what), __FILE__, __LINE__)
/* Print "PASS n checks" / "FAIL k of n" and return the process exit code. */
int gc_test_summary(const char* suite);

/* ---- 7. the resources folder: manifest, cartridge log, code guard -------- */
/* At run time every cartridge read is served from a named file of
 * the single resources folder (<dir>/data, written by the dev-only extractor
 * tools/standalone/extract.py). <dir>/data/MANIFEST.txt (first line
 * "# rush2049-resources v2") has one TSV line per entry:
 *   file id rom kind size sha1 vram image note consumed
 * kinds: raw (cartridge bytes [rom, rom+size) = the file), lzss / deflate (a
 * resource decoded; served by the loader endpoints, keyed by rom), segment
 * (the linear boot segment the IPL3 copies) / image (a DEFLATE code image
 * inflate_rom writes), and the sections of a segment / image: ipl3 (a data
 * section of the linear boot segment: shipped file loaded at vram, and the
 * cartridge bytes [rom, rom+size)), data (a data section of a DEFLATE image:
 * shipped file loaded at vram), text / ucode (code: NOT shipped, file "-"),
 * bss (zeroed by game code; documentation). Nothing here is compiled in. */
typedef struct {
    char file[112];   /* relative to <dir>/data; "-" = not shipped */
    int  id;          /* resource id, -1 = none */
    u32  rom;         /* cartridge offset (segment / its sections: linear cartridge address) */
    char kind[12];
    u32  size;
    u32  vram;        /* RDRAM address (segment / image / sections), 0 = none */
    char image[24];   /* owning segment / image name ("-" = none) */
    u32  consumed;    /* cartridge bytes the ROM decoder reads (lzss / deflate / image) */
    int  linear;      /* 1: bytes sit linearly on the cartridge (raw, segment + its sections) */
} GcResEntry;
/* Parse <dir>/data/MANIFEST.txt. 0 ok; -1 missing; -2 not a v2 manifest
 * (a pre-074 folder: rerun the extractor). Idempotent for the same dir. */
int  gc_res_open(const char* dir);
int  gc_res_is_open(void);
const char* gc_res_dir(void);
const GcResEntry* gc_res_entries(int* count);
/* first entry of `kind` (NULL: raw / lzss / deflate / image / segment) whose key == rom */
const GcResEntry* gc_res_find(u32 rom, const char* kind);
const GcResEntry* gc_res_find_name(const char* image, const char* kind, int nth);
/* file bytes [off, off+len) of an entry into dst; len 0 = to the end.
 * Returns bytes read, -1 on error (missing / short file). */
long gc_res_read(const GcResEntry* e, u32 off, void* dst, u32 len);
long gc_res_file_size(const GcResEntry* e);
/* Raw cartridge bytes [rom, rom+len) from the linear entries (raw resources,
 * shipped boot-segment data sections). 0 ok; -1 no entry covers the range;
 * -3 the range is code (text / ucode, not shipped). Callers make -1 / -3 a
 * LOUD fatal naming the range. */
int  gc_res_cart_read(u32 rom, void* dst, u32 len);

/* Cartridge access log ($RUSH_CARTLOG = file): one TSV line per access
 *   kind rom len dst served_by who
 * kind: pi (PI DMA), readio, ipl3, inflate, lzss, res (decoded resource),
 * ROM-IMAGE (a read served from a loaded ROM image: dev tools only),
 * ROM-OPEN / ROM-LOAD (gc_rom_load tried / opened a ROM file). `who` = the caller's context
 * (gc_cart_ctx). A summary line is appended at exit. */
void gc_cart_ctx(const char* who);          /* who is making the next accesses (static string) */
void gc_cart_log(const char* kind, u32 rom, u32 len, u32 dst, const char* served);
long gc_rom_image_reads(void);             /* reads served from a ROM image so far */

/* Code guard ($RUSH_GUARD_CODE=1, development check): the
 * RDRAM mirror is page-aligned and every whole page inside a code range
 * (text / ucode of the loaded images) is mprotect'ed PROT_NONE. Any read or
 * write of it stops the process with the N64 address and gc_guard_who(). */
int  gc_guard_enabled(void);
void gc_guard_add(u32 addr, u32 len);
void gc_guard_remove_overlapping(u32 addr, u32 len);
long gc_guard_protected_bytes(void);
extern const char* (*gc_guard_who)(void);

#ifdef __cplusplus
}
#endif
#endif /* GAMECORE_CORE_H */

/*
 * rdram_mirror — the RDRAM image of the test and export tools: allocation, the typed accessors (with bounds aborts), dump and fixture
 * loading, PI DMA into the image, the host-pointer / N64-address conversions and, on POSIX hosts, the code guard (RUSH_GUARD_CODE: the
 * image's code pages are protected and a SIGSEGV/SIGBUS handler reports accesses to them; off on Windows). Contract in rdram_mirror.h. Not
 * part of the game: the production library has no image of the console's memory.
 *
 * ROM: none (C helper)
 */
#ifndef _DEFAULT_SOURCE
#define _DEFAULT_SOURCE 1   /* MAP_ANON, sigaction on glibc under -std=c11 */
#endif
#include "rdram_mirror.h"

#include <stdio.h>
#include <stdlib.h>
#include <signal.h>
#include <unistd.h>
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>   /* VirtualAlloc image; the code guard is POSIX-only (off on Windows) */
#else
#include <sys/mman.h>
#include <sys/ucontext.h>
#endif
#if defined(__APPLE__) || defined(__GLIBC__)
#include <execinfo.h>
#define GC_HAVE_BACKTRACE 1
#endif

u8* gc_rdram = NULL;

/* ---- RDRAM mirror ------------------------------------------------------- */
/* The mirror is an anonymous mapping (zero-filled, page-aligned) so the code
 * guard (sec. 7) can mprotect whole pages of it. Other tools may point
 * gc_rdram at their own buffer (mipsi oracles); only our mapping is freed. */
static u8* s_rdram_mine;
static void guard_reset(void);
int gc_rdram_init(void)
{
    if (gc_rdram) return 0;
#ifdef _WIN32
    void* m = VirtualAlloc(NULL, GC_RDRAM_SIZE, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
    if (!m) gc_fatal("cannot allocate %u-byte RDRAM mirror", GC_RDRAM_SIZE);
#else
    void* m = mmap(NULL, GC_RDRAM_SIZE, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANON, -1, 0);
    if (m == MAP_FAILED) gc_fatal("cannot allocate %u-byte RDRAM mirror", GC_RDRAM_SIZE);
#endif
    gc_rdram = s_rdram_mine = (u8*)m;
    return 0;
}

void gc_rdram_clear(void)
{
    gc_rdram_init();
    guard_reset();
    memset(gc_rdram, 0, GC_RDRAM_SIZE);
}

int gc_addr_valid(u32 addr, u32 len)
{
    u32 p = GC_PHYS(addr);
    return p < GC_RDRAM_SIZE && len <= GC_RDRAM_SIZE - p;
}

#ifdef PP_CALLREC
/* the per-call recorder (tools/native/record_calls.py) sees the words a hand port reads and writes through the gc_* accessors too */
extern int pp_cr_active;
void pp_cr_touch(u32 a, u32 n);
#endif

u8* gc_ptr(u32 addr, u32 len)
{
#ifdef PP_CALLREC
    if (__builtin_expect(pp_cr_active, 0) && gc_addr_valid(addr, len)) {
        static int in_touch;                 /* the recorder reads the words it records through the accessors */
        if (!in_touch) { in_touch = 1; pp_cr_touch(addr, len); in_touch = 0; }
    }
#endif
    if (!gc_addr_valid(addr, len))
        gc_fatal("RDRAM access out of range: addr=0x%08X len=0x%X", addr, len);
    gc_rdram_init();
    return gc_rdram + GC_PHYS(addr);
}

const GcMemOps *gc_mem_ops;

u8  gc_r8 (u32 a) { if (gc_mem_ops) return gc_mem_ops->r8(a); return *gc_ptr(a, 1); }
u16 gc_r16(u32 a) { if (gc_mem_ops) return gc_mem_ops->r16(a); return gc_be16(gc_ptr(a, 2)); }
u32 gc_r32(u32 a) { if (gc_mem_ops) return gc_mem_ops->r32(a); return gc_be32(gc_ptr(a, 4)); }
u64 gc_r64(u32 a) { if (gc_mem_ops) return ((u64)gc_mem_ops->r32(a) << 32) | gc_mem_ops->r32(a + 4);
    const u8* p = gc_ptr(a, 8);
    return ((u64)gc_be32(p) << 32) | gc_be32(p + 4); }
s8  gc_rs8 (u32 a) { return (s8)gc_r8(a); }
s16 gc_rs16(u32 a) { return (s16)gc_r16(a); }
s32 gc_rs32(u32 a) { return (s32)gc_r32(a); }
f32 gc_rf32(u32 a) { return gc_f32_from_bits(gc_r32(a)); }

void gc_w8 (u32 a, u8 v)  { if (gc_mem_ops) { gc_mem_ops->w8(a, v); return; } *gc_ptr(a, 1) = v; }
void gc_w16(u32 a, u16 v) { if (gc_mem_ops) { gc_mem_ops->w16(a, v); return; } u8* p = gc_ptr(a, 2); p[0] = (u8)(v >> 8); p[1] = (u8)v; }
void gc_w32(u32 a, u32 v) { if (gc_mem_ops) { gc_mem_ops->w32(a, v); return; } gc_put_be32(gc_ptr(a, 4), v); }
void gc_w64(u32 a, u64 v) { if (gc_mem_ops) { gc_mem_ops->w32(a, (u32)(v >> 32)); gc_mem_ops->w32(a + 4, (u32)v); return; }
    u8* p = gc_ptr(a, 8);
    gc_put_be32(p, (u32)(v >> 32)); gc_put_be32(p + 4, (u32)v); }
void gc_wf32(u32 a, f32 v) { gc_w32(a, gc_bits_from_f32(v)); }

void gc_read(u32 a, void* dst, u32 len)        { if (gc_mem_ops) { gc_mem_ops->read(a, dst, len); return; } memcpy(dst, gc_ptr(a, len), len); }
void gc_write(u32 a, const void* src, u32 len) { if (gc_mem_ops) { gc_mem_ops->write(a, src, len); return; } memcpy(gc_ptr(a, len), src, len); }

void gc_read_words(u32 a, u32* dst, u32 count)
{
    if (gc_mem_ops) { for (u32 i = 0; i < count; i++) dst[i] = gc_mem_ops->r32(a + 4 * i); return; }
    const u8* p = gc_ptr(a, count * 4);
    for (u32 i = 0; i < count; i++) dst[i] = gc_be32(p + 4 * i);
}

void gc_read_f32s(u32 a, f32* dst, u32 count)
{
    if (gc_mem_ops) { for (u32 i = 0; i < count; i++) dst[i] = gc_f32_from_bits(gc_mem_ops->r32(a + 4 * i)); return; }
    const u8* p = gc_ptr(a, count * 4);
    for (u32 i = 0; i < count; i++) dst[i] = gc_bef32(p + 4 * i);
}

/* ---- dumps -------------------------------------------------------------- */
void gc_deswap_words(void* buf, size_t len)
{
    u8* b = (u8*)buf;
    if (len & 3) gc_fatal("gc_deswap_words: length %zu not a multiple of 4", len);
    for (size_t i = 0; i < len; i += 4) {
        u8 t0 = b[i], t1 = b[i + 1];
        b[i] = b[i + 3]; b[i + 1] = b[i + 2];
        b[i + 2] = t1;   b[i + 3] = t0;
    }
}


static long file_size(FILE* f)
{
    if (fseek(f, 0, SEEK_END) != 0) return -1;
    long n = ftell(f);
    fseek(f, 0, SEEK_SET);
    return n;
}

long gc_rdram_load_file(const char* path, u32 addr, int wordswapped)
{
    FILE* f = fopen(path, "rb");
    if (!f) { fprintf(stderr, "gamecore: cannot open %s\n", path); return -1; }
    long n = file_size(f);
    if (n < 0 || !gc_addr_valid(addr, (u32)n)) {
        fprintf(stderr, "gamecore: %s (%ld bytes) does not fit at 0x%08X\n", path, n, addr);
        fclose(f);
        return -1;
    }
    if (wordswapped && ((n & 3) || (GC_PHYS(addr) & 3))) {
        fprintf(stderr, "gamecore: word-swapped load of %s needs 4-byte alignment\n", path);
        fclose(f);
        return -1;
    }
    u8* dst = gc_ptr(addr, (u32)n);
    size_t got = fread(dst, 1, (size_t)n, f);
    fclose(f);
    if (got != (size_t)n) { fprintf(stderr, "gamecore: short read %s\n", path); return -1; }
    if (wordswapped) gc_deswap_words(dst, (size_t)n);
    return n;
}

int gc_dump_detect(const char* path)
{
    u8 w[4];
    FILE* f = fopen(path, "rb");
    if (!f) return -1;
    int ok = fseek(f, 0x400, SEEK_SET) == 0 && fread(w, 1, 4, f) == 4;
    fclose(f);
    if (!ok) return -1;
    if (gc_be32(w) == GC_BOOT_ENTRY_WORD) return GC_DUMP_BIGENDIAN;
    gc_deswap_words(w, 4);
    if (gc_be32(w) == GC_BOOT_ENTRY_WORD) return GC_DUMP_SWAPPED;
    return -1;
}

static int resolve_mode(const char* path, int mode)
{
    if (mode != GC_DUMP_AUTO) return mode;
    int m = gc_dump_detect(path);
    if (m < 0) {
        fprintf(stderr, "gamecore: %s: byte order undetectable (no boot word at 0x400); "
                        "assuming word-swapped\n", path);
        m = GC_DUMP_SWAPPED;
    }
    return m;
}

long gc_rdram_load_dump_ex(const char* path, int mode)
{
    if (!gc_file_exists(path)) { fprintf(stderr, "gamecore: cannot open %s\n", path); return -1; }
    return gc_rdram_load_file(path, 0, resolve_mode(path, mode) == GC_DUMP_SWAPPED);
}

long gc_rdram_load_dump(const char* path) { return gc_rdram_load_dump_ex(path, GC_DUMP_AUTO); }

int gc_dump_read_slice_ex(const char* path, int mode, u32 addr, void* dst, u32 len)
{
    if (!gc_file_exists(path)) return -1;
    int swapped = resolve_mode(path, mode) == GC_DUMP_SWAPPED;
    u32 p = GC_PHYS(addr);
    u32 a0 = p & ~3u;                         /* word-aligned window */
    u32 a1 = (p + len + 3) & ~3u;
    FILE* f = fopen(path, "rb");
    if (!f) return -1;
    u8* tmp = (u8*)malloc(a1 - a0 ? a1 - a0 : 4);
    int ok = tmp && fseek(f, a0, SEEK_SET) == 0 &&
             fread(tmp, 1, a1 - a0, f) == a1 - a0;
    fclose(f);
    if (ok) {
        if (swapped) gc_deswap_words(tmp, a1 - a0);
        memcpy(dst, tmp + (p - a0), len);
    }
    free(tmp);
    return ok ? 0 : -1;
}

int gc_dump_read_slice(const char* path, u32 addr, void* dst, u32 len)
{
    return gc_dump_read_slice_ex(path, GC_DUMP_AUTO, addr, dst, len);
}

int gc_rdram_save_slice(const char* path, u32 addr, u32 len)
{
    const u8* src = gc_ptr(addr, len);
    FILE* f = fopen(path, "wb");
    if (!f) return -1;
    size_t w = fwrite(src, 1, len, f);
    fclose(f);
    return w == len ? 0 : -1;
}

/* ---- fixtures ---------------------------------------------------------- */
static int read_be32(FILE* f, u32* out)
{
    u8 b[4];
    if (fread(b, 1, 4, f) != 4) return -1;
    *out = gc_be32(b);
    return 0;
}
static int write_be32(FILE* f, u32 v)
{
    u8 b[4];
    gc_put_be32(b, v);
    return fwrite(b, 1, 4, f) == 4 ? 0 : -1;
}

int gc_fixture_load(const char* path)
{
    FILE* f = fopen(path, "rb");
    if (!f) return -1;
    char magic[4];
    u32 ver = 0, count = 0, end = 0;
    int ok = fread(magic, 1, 4, f) == 4 && memcmp(magic, "GCFX", 4) == 0 &&
             read_be32(f, &ver) == 0 && ver == 1 && read_be32(f, &count) == 0;
    for (u32 i = 0; ok && i < count; i++) {
        u32 addr, len;
        ok = read_be32(f, &addr) == 0 && read_be32(f, &len) == 0 && gc_addr_valid(addr, len) &&
             fread(gc_ptr(addr, len), 1, len, f) == len;
    }
    ok = ok && read_be32(f, &end) == 0 && end == 0x454E4421u;
    fclose(f);
    if (!ok) { fprintf(stderr, "gamecore: bad fixture %s\n", path); return -1; }
    return (int)count;
}

int gc_fixture_save(const char* path, const GcSlice* slices, int count)
{
    FILE* f = fopen(path, "wb");
    if (!f) return -1;
    int ok = fwrite("GCFX", 1, 4, f) == 4 && write_be32(f, 1) == 0 &&
             write_be32(f, (u32)count) == 0;
    for (int i = 0; ok && i < count; i++)
        ok = write_be32(f, slices[i].addr) == 0 && write_be32(f, slices[i].len) == 0 &&
             fwrite(gc_ptr(slices[i].addr, slices[i].len), 1, slices[i].len, f) == slices[i].len;
    ok = ok && write_be32(f, 0x454E4421u) == 0;
    fclose(f);
    return ok ? 0 : -1;
}

/* ---- PI DMA into the image, address conversions ------------------------- */
int gc_pi_dma_to_rdram(u32 romOff, u32 vAddr, u32 size)
{
    if (gc_mem_ops) {                    /* the native state's address view: read into a buffer, store through it */
        u8* tmp = (u8*)malloc(size ? size : 1);
        int rc = gc_pi_read(romOff, tmp, size);
        if (rc == 0) gc_write(vAddr, tmp, size);
        free(tmp);
        return rc;
    }
    return gc_pi_read(romOff, gc_ptr(vAddr, size), size);
}

u32 osVirtualToPhysical(void* p)
{
    gc_rdram_init();
    u8* b = (u8*)p;
    if (b < gc_rdram || b >= gc_rdram + GC_RDRAM_SIZE)
        gc_fatal("osVirtualToPhysical: host pointer %p not in RDRAM mirror", p);
    return (u32)(b - gc_rdram);
}

void* osPhysicalToVirtual(u32 addr) { return gc_ptr(addr, 1); }

/* -- code guard -- */
const char* (*gc_guard_who)(void);
#define GC_GUARD_MAX 64
static struct { u32 lo, hi; } s_guard[GC_GUARD_MAX];   /* protected physical page spans */
static int s_guard_n;
static int s_guard_on = -1;
static long s_guard_bytes;
#ifdef _WIN32
/* Windows: no SIGSEGV/ucontext guard; RUSH_GUARD_CODE is a development switch
 * of the POSIX builds. The guard bookkeeping below stays, protection is off. */
#define PROT_NONE 0
#define PROT_READ 1
#define PROT_WRITE 2
static size_t guard_page(void) { return 4096u; }
int gc_guard_enabled(void) { s_guard_on = 0; return 0; }
static void guard_set(u32 lo, u32 hi, int prot) { (void)lo; (void)hi; (void)prot; }
#else
static size_t guard_page(void) { long p = sysconf(_SC_PAGESIZE); return p > 0 ? (size_t)p : 4096u; }

static void guard_set(u32 lo, u32 hi, int prot);
/* 1 if the faulting access was a store (arm64: ESR WnR bit; x86-64: page
 * fault error code bit 1), 0 load, -1 unknown */
static int guard_is_write(void* uc)
{
#if defined(__APPLE__) && defined(__aarch64__)
    ucontext_t* u = (ucontext_t*)uc;
    return (int)((u->uc_mcontext->__es.__esr >> 6) & 1);
#elif defined(__APPLE__) && defined(__x86_64__)
    ucontext_t* u = (ucontext_t*)uc;
    return (int)((u->uc_mcontext->__es.__err >> 1) & 1);
#else
    (void)uc;
    return -1;
#endif
}

static void guard_handler(int sig, siginfo_t* si, void* uc)
{
    u8* a = (u8*)si->si_addr;
    if (s_rdram_mine && a >= s_rdram_mine && a < s_rdram_mine + GC_RDRAM_SIZE) {
        u32 phys = (u32)(a - s_rdram_mine);
        for (int i = 0; i < s_guard_n; i++) {
            if (phys < s_guard[i].lo || phys >= s_guard[i].hi) continue;
            /* A STORE into a code range means the game reuses that memory
             * (an overlay region freed back to the heap: the heap free fills
             * the block): on the N64 nothing stores into
             * resident code, so the image is gone there. Release the span and
             * retry the store. A LOAD is a read of code bytes: a bug. */
            if (guard_is_write(uc) == 1) {
                char msg[200];
                const char* who = gc_guard_who ? gc_guard_who() : NULL;
                int n = snprintf(msg, sizeof msg, "gamecore code guard: store at N64 0x%08X by %s: span 0x%08X..0x%08X "
                                 "released (memory reused)\n", 0x80000000u | phys, who ? who : "?",
                                 0x80000000u | s_guard[i].lo, 0x80000000u | s_guard[i].hi);
                if (n > 0) { ssize_t w = write(2, msg, (size_t)n); (void)w; }
                gc_cart_log("GUARD-RELEASE", 0, s_guard[i].hi - s_guard[i].lo, 0x80000000u | phys, who);
                guard_set(s_guard[i].lo, s_guard[i].hi, PROT_READ | PROT_WRITE);
                s_guard_bytes -= s_guard[i].hi - s_guard[i].lo;
                s_guard[i] = s_guard[--s_guard_n];
                return;
            }
            char msg[400];
            const char* who = gc_guard_who ? gc_guard_who() : NULL;
            int n = snprintf(msg, sizeof msg,
                             "gamecore CODE GUARD: access to code bytes (not shipped) at N64 0x%08X "
                             "(guarded span 0x%08X..0x%08X) by %s\n",
                             0x80000000u | phys, 0x80000000u | s_guard[i].lo, 0x80000000u | s_guard[i].hi,
                             who ? who : "?");
            if (n > 0) { ssize_t w = write(2, msg, (size_t)n); (void)w; }
            gc_cart_log("CODE-GUARD", 0, 0, 0x80000000u | phys, who);
            gc_cart_log_close();
#ifdef GC_HAVE_BACKTRACE
            void* bt[48];
            int k = backtrace(bt, 48);
            backtrace_symbols_fd(bt, k, 2);
#endif
            _exit(86);
        }
    }
    signal(sig, SIG_DFL);                 /* not ours: the default action on re-fault */
}

int gc_guard_enabled(void)
{
    if (s_guard_on < 0) {
        const char* e = getenv("RUSH_GUARD_CODE");
        s_guard_on = e && *e && *e != '0';
        if (s_guard_on) {
            struct sigaction sa;
            memset(&sa, 0, sizeof sa);
            sa.sa_sigaction = guard_handler;
            sa.sa_flags = SA_SIGINFO;
            sigemptyset(&sa.sa_mask);
            sigaction(SIGSEGV, &sa, NULL);
            sigaction(SIGBUS, &sa, NULL);
        }
    }
    return s_guard_on;
}

static void guard_set(u32 lo, u32 hi, int prot)
{
    if (hi > lo) mprotect(s_rdram_mine + lo, hi - lo, prot);
}

#endif /* _WIN32 */

void gc_guard_add(u32 addr, u32 len)
{
    if (!gc_guard_enabled() || !len) return;
    gc_rdram_init();
    if (gc_rdram != s_rdram_mine || s_guard_n >= GC_GUARD_MAX) return;
    size_t pg = guard_page();
    u32 p = GC_PHYS(addr);
    u32 lo = (u32)((p + pg - 1) / pg * pg), hi = (u32)((p + len) / pg * pg);
    if (hi <= lo) return;
    s_guard[s_guard_n].lo = lo; s_guard[s_guard_n].hi = hi; s_guard_n++;
    s_guard_bytes += hi - lo;
    guard_set(lo, hi, PROT_NONE);
}

void gc_guard_remove_overlapping(u32 addr, u32 len)
{
    if (s_guard_n <= 0 || !s_rdram_mine) return;
    u32 p = GC_PHYS(addr), q = p + len;
    for (int i = 0; i < s_guard_n; ) {
        if (s_guard[i].lo < q && p < s_guard[i].hi) {
            guard_set(s_guard[i].lo, s_guard[i].hi, PROT_READ | PROT_WRITE);
            s_guard_bytes -= s_guard[i].hi - s_guard[i].lo;
            s_guard[i] = s_guard[--s_guard_n];
        } else i++;
    }
}

static void guard_reset(void)
{
    if (s_rdram_mine)
        for (int i = 0; i < s_guard_n; i++) guard_set(s_guard[i].lo, s_guard[i].hi, PROT_READ | PROT_WRITE);
    s_guard_n = 0;
    s_guard_bytes = 0;
}

long gc_guard_protected_bytes(void) { return s_guard_bytes; }


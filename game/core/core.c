/*
 * core — RDRAM mirror, dump loader, ROM image and resources folder of the host layer.
 *
 * Implements the API in core.h: allocation of the 8 MB big-endian RDRAM mirror and the
 * typed read and write accessors over it (with bounds aborts), word de-swapping and
 * byte-order detection of dumps, fixture and slice load/save, the ROM image and its
 * byte accessors, the resources folder (manifest open, lookup of entries by ROM address
 * or name, reads) with the cartridge read log, and the GC_STUB hit counters. On POSIX
 * hosts it also provides the code guard: with RUSH_GUARD_CODE set it write-protects the
 * mirror's code pages and a SIGSEGV/SIGBUS handler reports stores into them (disabled
 * on Windows).
 *
 * ROM: none (C helper)
 */
#ifndef _DEFAULT_SOURCE
#define _DEFAULT_SOURCE 1   /* MAP_ANON, sigaction on glibc under -std=c11 */
#endif
#include "core.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <signal.h>
#include <unistd.h>
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>   /* VirtualAlloc mirror; the code guard is POSIX-only (off on Windows) */
#else
#include <sys/mman.h>
#include <sys/ucontext.h>
#endif
#if defined(__APPLE__) || defined(__GLIBC__)
#include <execinfo.h>
#define GC_HAVE_BACKTRACE 1
#endif

u8* gc_rdram = NULL;
int gc_test_failures = 0;
int gc_test_checks = 0;

void gc_fatal(const char* fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    fputs("gamecore FATAL: ", stderr);
    vfprintf(stderr, fmt, ap);
    fputc('\n', stderr);
    va_end(ap);
#ifdef GC_HAVE_BACKTRACE
    if (getenv("GC_FATAL_BT")) { void* bt[40]; int n = backtrace(bt, 40); backtrace_symbols_fd(bt, n, 2); }   /* development: where the fatal came from */
#endif
    abort();
}

void gc_stub_note(const char* file, int line, const char* why)
{
    fprintf(stderr, "STUB: %s:%d %s\n", file, line, why);
}

/* GC_STUB sites: cumulative per process */
static GcStubSite* s_stub_head;
static GcStubSite** s_stub_tail = &s_stub_head;
void gc_stub_hit(GcStubSite* site, const char* file, int line, const char* why)
{
    if (site->count++ == 0) {
        site->file = file; site->line = line; site->why = why; site->mark = 0; site->next = NULL;
        *s_stub_tail = site; s_stub_tail = &site->next;
        gc_stub_note(file, line, why);
    }
}
const GcStubSite* gc_stub_sites(void) { return s_stub_head; }
long gc_stub_total(void)
{
    long t = 0;
    for (const GcStubSite* s = s_stub_head; s; s = s->next) t += s->count;
    return t;
}
void gc_stub_frame_mark(void)
{
    for (GcStubSite* s = s_stub_head; s; s = s->next) s->mark = s->count;
}
long gc_stub_frame_total(void)
{
    long t = 0;
    for (const GcStubSite* s = s_stub_head; s; s = s->next) t += s->count - s->mark;
    return t;
}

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

void gc_rdram_free(void)
{
    if (gc_rdram && gc_rdram == s_rdram_mine) {
        guard_reset();
#ifdef _WIN32
        VirtualFree(gc_rdram, 0, MEM_RELEASE);
#else
        munmap(gc_rdram, GC_RDRAM_SIZE);
#endif
        s_rdram_mine = NULL;
    }
    gc_rdram = NULL;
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
f64 gc_rf64(u32 a) { u64 u = gc_r64(a); f64 d; memcpy(&d, &u, 8); return d; }

void gc_w8 (u32 a, u8 v)  { if (gc_mem_ops) { gc_mem_ops->w8(a, v); return; } *gc_ptr(a, 1) = v; }
void gc_w16(u32 a, u16 v) { if (gc_mem_ops) { gc_mem_ops->w16(a, v); return; } u8* p = gc_ptr(a, 2); p[0] = (u8)(v >> 8); p[1] = (u8)v; }
void gc_w32(u32 a, u32 v) { if (gc_mem_ops) { gc_mem_ops->w32(a, v); return; } gc_put_be32(gc_ptr(a, 4), v); }
void gc_w64(u32 a, u64 v) { if (gc_mem_ops) { gc_mem_ops->w32(a, (u32)(v >> 32)); gc_mem_ops->w32(a + 4, (u32)v); return; }
    u8* p = gc_ptr(a, 8);
    gc_put_be32(p, (u32)(v >> 32)); gc_put_be32(p + 4, (u32)v); }
void gc_wf32(u32 a, f32 v) { gc_w32(a, gc_bits_from_f32(v)); }
void gc_wf64(u32 a, f64 v) { u64 u; memcpy(&u, &v, 8); gc_w64(a, u); }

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

int gc_file_exists(const char* path)
{
    FILE* f = path ? fopen(path, "rb") : NULL;
    if (!f) return 0;
    fclose(f);
    return 1;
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

/* ---- ROM image ---------------------------------------------------------- */
static u8* s_rom = NULL;
static u32 s_rom_size = 0;

static long s_rom_reads;
long gc_rom_image_reads(void) { return s_rom_reads; }

int gc_rom_load(const char* path)
{
    if (!path) path = getenv("GC_ROM");
    if (!path) path = GC_ROM_DEFAULT_PATH;
    gc_cart_log("ROM-OPEN", 0, 0, 0, path);       /* every attempt (the no-ROM gate) */
    FILE* f = fopen(path, "rb");
    if (!f) return -1;
    gc_cart_log("ROM-LOAD", 0, 0, 0, path);
    long n = file_size(f);
    if (n <= 0 || n > 0x4000000) { fclose(f); return -1; }
    u8* buf = (u8*)malloc((size_t)n);
    if (!buf || fread(buf, 1, (size_t)n, f) != (size_t)n) { fclose(f); free(buf); return -1; }
    fclose(f);
    /* .z64 magic 80 37 12 40 (big-endian). Refuse byte-swapped images. */
    if (!(buf[0] == 0x80 && buf[1] == 0x37 && buf[2] == 0x12 && buf[3] == 0x40)) {
        fprintf(stderr, "gamecore: %s is not a big-endian .z64\n", path);
        free(buf);
        return -1;
    }
    free(s_rom);
    s_rom = buf;
    s_rom_size = (u32)n;
    return 0;
}

/* every hand-out of the image counts as a ROM-image read */
const u8* gc_rom_data(void) { if (s_rom) s_rom_reads++; return s_rom; }
u32 gc_rom_size(void) { return s_rom_size; }

static const u8* rom_at(u32 off, u32 len)
{
    if (!s_rom) gc_fatal("ROM read 0x%X before gc_rom_load()", off);
    s_rom_reads++;
    if (off > s_rom_size || len > s_rom_size - off)
        gc_fatal("ROM read out of range: 0x%X+0x%X", off, len);
    return s_rom + off;
}
u8  gc_rom_r8 (u32 o) { return *rom_at(o, 1); }
u16 gc_rom_r16(u32 o) { return gc_be16(rom_at(o, 2)); }
u32 gc_rom_r32(u32 o) { return gc_be32(rom_at(o, 4)); }
f32 gc_rom_rf32(u32 o) { return gc_bef32(rom_at(o, 4)); }

/* ---- 7. resources folder: manifest, cartridge log, code guard ----------- */
/* Contract in core.h sec. 7. */
#define GC_RES_MAX 1024
static GcResEntry s_res[GC_RES_MAX];
static int s_res_n = -1;               /* -1: no manifest open */
static char s_res_dir[1024];

static u32 res_hex(const char* t)
{
    if (!t || !*t || *t == '-') return 0;
    return (u32)strtoul(t, NULL, 16);
}

int gc_res_open(const char* dir)
{
    if (!dir) return -1;
    if (s_res_n >= 0 && !strcmp(dir, s_res_dir)) return 0;
    char p[1200];
    snprintf(p, sizeof p, "%s/data/MANIFEST.txt", dir);
    FILE* f = fopen(p, "r");
    if (!f) return -1;
    char line[1024];
    if (!fgets(line, sizeof line, f) || strncmp(line, "# rush2049-resources v2", 23) != 0) {
        fclose(f);
        fprintf(stderr, "gamecore: %s is not a v2 resources manifest (a pre-references/rom-and-resources.md folder): "
                        "rerun python3 tools/standalone/extract.py %s\n", p, dir);
        return -2;
    }
    int n = 0;
    while (fgets(line, sizeof line, f)) {
        if (line[0] == '#' || line[0] == '\n') continue;
        char* col[10] = { 0 };
        int k = 0;
        char* c = line;
        while (k < 10) {
            col[k++] = c;
            char* t = strchr(c, '\t');
            if (!t) { char* nl = strchr(c, '\n'); if (nl) *nl = 0; break; }
            *t = 0; c = t + 1;
        }
        if (k < 10 || n >= GC_RES_MAX) continue;
        GcResEntry* e = &s_res[n];
        memset(e, 0, sizeof *e);
        snprintf(e->file, sizeof e->file, "%s", col[0]);
        e->id = col[1][0] == '-' ? -1 : atoi(col[1]);
        e->rom = res_hex(col[2]);
        snprintf(e->kind, sizeof e->kind, "%s", col[3]);
        e->size = res_hex(col[4]);
        e->vram = res_hex(col[6]);
        snprintf(e->image, sizeof e->image, "%s", col[7]);
        e->consumed = res_hex(col[9]);
        n++;
    }
    fclose(f);
    /* linear: raw resources, the segment and every section of a segment */
    for (int i = 0; i < n; i++) {
        GcResEntry* e = &s_res[i];
        if (!strcmp(e->kind, "raw") || !strcmp(e->kind, "segment")) { e->linear = 1; continue; }
        for (int j = 0; j < n; j++)
            if (!strcmp(s_res[j].kind, "segment") && !strcmp(s_res[j].image, e->image)) e->linear = 1;
    }
    s_res_n = n;
    snprintf(s_res_dir, sizeof s_res_dir, "%s", dir);
    return 0;
}

int gc_res_is_open(void) { return s_res_n >= 0; }
const char* gc_res_dir(void) { return s_res_n >= 0 ? s_res_dir : NULL; }
const GcResEntry* gc_res_entries(int* count) { if (count) *count = s_res_n < 0 ? 0 : s_res_n; return s_res; }

static int res_is_keyed(const char* k)
{
    return !strcmp(k, "raw") || !strcmp(k, "lzss") || !strcmp(k, "deflate") ||
           !strcmp(k, "image") || !strcmp(k, "segment");
}

const GcResEntry* gc_res_find(u32 rom, const char* kind)
{
    for (int i = 0; i < s_res_n; i++) {
        const GcResEntry* e = &s_res[i];
        if (e->rom != rom) continue;
        if (kind ? !strcmp(e->kind, kind) : res_is_keyed(e->kind)) return e;
    }
    return NULL;
}

const GcResEntry* gc_res_find_name(const char* image, const char* kind, int nth)
{
    for (int i = 0; i < s_res_n; i++) {
        const GcResEntry* e = &s_res[i];
        if (strcmp(e->image, image) || (kind && strcmp(e->kind, kind))) continue;
        if (nth-- == 0) return e;
    }
    return NULL;
}

static FILE* res_fopen(const GcResEntry* e)
{
    if (!e || s_res_n < 0 || e->file[0] == '-') return NULL;
    char p[1300];
    snprintf(p, sizeof p, "%s/data/%s", s_res_dir, e->file);
    return fopen(p, "rb");
}

long gc_res_file_size(const GcResEntry* e)
{
    FILE* f = res_fopen(e);
    if (!f) return -1;
    long n = file_size(f);
    fclose(f);
    return n;
}

long gc_res_read(const GcResEntry* e, u32 off, void* dst, u32 len)
{
    FILE* f = res_fopen(e);
    if (!f) return -1;
    long sz = file_size(f);
    if (len == 0) len = sz > off ? (u32)(sz - off) : 0;
    if (off + (long)len > sz || fseek(f, off, SEEK_SET) != 0 ||
        fread(dst, 1, len, f) != len) { fclose(f); return -1; }
    fclose(f);
    return len;
}

int gc_res_cart_read(u32 rom, void* dst, u32 len)
{
    u8* out = (u8*)dst;
    while (len) {
        const GcResEntry* hit = NULL;
        for (int i = 0; i < s_res_n; i++) {
            const GcResEntry* e = &s_res[i];
            if (!e->linear || !e->size || !strcmp(e->kind, "segment") || !strcmp(e->kind, "bss")) continue;   /* raw, ipl3, text, ucode */
            if (rom >= e->rom && rom - e->rom < e->size) { hit = e; break; }
        }
        if (!hit) return -1;
        if (hit->file[0] == '-') return -3;          /* text / ucode: code is not shipped */
        u32 within = rom - hit->rom, n = hit->size - within;
        if (n > len) n = len;
        if (gc_res_read(hit, within, out, n) != n) return -1;
        out += n; rom += n; len -= n;
    }
    return 0;
}

/* -- cartridge access log -- */
static FILE* s_cart_log;
static int s_cart_log_state;           /* 0 unknown, 1 on, -1 off */
static const char* s_cart_who;
static long s_cart_n;
void gc_cart_ctx(const char* who) { s_cart_who = who; }
static void cart_log_close(void)
{
    if (s_cart_log) {
        fprintf(s_cart_log, "# summary accesses=%ld rom_image_reads=%ld\n", s_cart_n, s_rom_reads);
        fclose(s_cart_log);
        s_cart_log = NULL;
    }
}
void gc_cart_log(const char* kind, u32 rom, u32 len, u32 dst, const char* served)
{
    if (s_cart_log_state == 0) {
        const char* p = getenv("RUSH_CARTLOG");
        s_cart_log = p && *p ? fopen(p, "a") : NULL;
        s_cart_log_state = s_cart_log ? 1 : -1;
        if (s_cart_log) {
            setvbuf(s_cart_log, NULL, _IOLBF, 0);
            fprintf(s_cart_log, "# pid %d kind rom len dst served_by who\n", getpid());
            atexit(cart_log_close);
        }
    }
    s_cart_n++;
    if (s_cart_log_state > 0)
        fprintf(s_cart_log, "%s\t0x%06X\t0x%X\t0x%08X\t%s\t%s\n", kind, rom, len, dst,
                served ? served : "-", s_cart_who ? s_cart_who : "-");
}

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
            cart_log_close();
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

/* ---- test helpers ------------------------------------------------------- */
int gc_check_impl(int ok, const char* what, const char* file, int line)
{
    gc_test_checks++;
    if (!ok) {
        gc_test_failures++;
        fprintf(stderr, "  FAIL %s:%d %s\n", file, line, what);
    }
    return ok;
}

int gc_check_f32_impl(f32 got, f32 want, f32 tol, const char* what,
                      const char* file, int line)
{
    f32 d = got - want;
    if (d < 0) d = -d;
    int ok = d <= tol && got == got;
    gc_test_checks++;
    if (!ok) {
        gc_test_failures++;
        fprintf(stderr, "  FAIL %s:%d %s: got %.9g want %.9g (tol %.3g)\n",
                file, line, what, (double)got, (double)want, (double)tol);
    }
    return ok;
}

int gc_check_u32_impl(u32 got, u32 want, const char* what, const char* file, int line)
{
    gc_test_checks++;
    if (got != want) {
        gc_test_failures++;
        fprintf(stderr, "  FAIL %s:%d %s: got 0x%08X want 0x%08X\n", file, line, what, got, want);
        return 0;
    }
    return 1;
}

int gc_test_summary(const char* suite)
{
    if (gc_test_failures) {
        printf("FAIL %s: %d of %d checks failed\n", suite, gc_test_failures, gc_test_checks);
        return 1;
    }
    printf("PASS %s: %d checks\n", suite, gc_test_checks);
    return 0;
}

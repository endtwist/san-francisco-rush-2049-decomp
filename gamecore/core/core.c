/* gamecore/core/core.c — RDRAM mirror, dump loader, ROM image, test helpers.
 * API + contracts: core.h. Validation: core/test_core.c (run by core/test.sh). */
#include "core.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>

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
    abort();
}

void gc_stub_note(const char* file, int line, const char* why)
{
    fprintf(stderr, "STUB: %s:%d %s\n", file, line, why);
}

/* GC_STUB sites: cumulative per process (docs/073 sec. 7) */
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
int gc_rdram_init(void)
{
    if (gc_rdram) return 0;
    gc_rdram = (u8*)calloc(1, GC_RDRAM_SIZE);
    if (!gc_rdram) gc_fatal("cannot allocate %u-byte RDRAM mirror", GC_RDRAM_SIZE);
    return 0;
}

void gc_rdram_clear(void)
{
    gc_rdram_init();
    memset(gc_rdram, 0, GC_RDRAM_SIZE);
}

void gc_rdram_free(void)
{
    free(gc_rdram);
    gc_rdram = NULL;
}

int gc_addr_valid(u32 addr, u32 len)
{
    u32 p = GC_PHYS(addr);
    return p < GC_RDRAM_SIZE && len <= GC_RDRAM_SIZE - p;
}

u8* gc_ptr(u32 addr, u32 len)
{
    if (!gc_addr_valid(addr, len))
        gc_fatal("RDRAM access out of range: addr=0x%08X len=0x%X", addr, len);
    gc_rdram_init();
    return gc_rdram + GC_PHYS(addr);
}

u8  gc_r8 (u32 a) { return *gc_ptr(a, 1); }
u16 gc_r16(u32 a) { return gc_be16(gc_ptr(a, 2)); }
u32 gc_r32(u32 a) { return gc_be32(gc_ptr(a, 4)); }
u64 gc_r64(u32 a) { const u8* p = gc_ptr(a, 8);
    return ((u64)gc_be32(p) << 32) | gc_be32(p + 4); }
s8  gc_rs8 (u32 a) { return (s8)gc_r8(a); }
s16 gc_rs16(u32 a) { return (s16)gc_r16(a); }
s32 gc_rs32(u32 a) { return (s32)gc_r32(a); }
f32 gc_rf32(u32 a) { return gc_f32_from_bits(gc_r32(a)); }
f64 gc_rf64(u32 a) { u64 u = gc_r64(a); f64 d; memcpy(&d, &u, 8); return d; }

void gc_w8 (u32 a, u8 v)  { *gc_ptr(a, 1) = v; }
void gc_w16(u32 a, u16 v) { u8* p = gc_ptr(a, 2); p[0] = (u8)(v >> 8); p[1] = (u8)v; }
void gc_w32(u32 a, u32 v) { gc_put_be32(gc_ptr(a, 4), v); }
void gc_w64(u32 a, u64 v) { u8* p = gc_ptr(a, 8);
    gc_put_be32(p, (u32)(v >> 32)); gc_put_be32(p + 4, (u32)v); }
void gc_wf32(u32 a, f32 v) { gc_w32(a, gc_bits_from_f32(v)); }
void gc_wf64(u32 a, f64 v) { u64 u; memcpy(&u, &v, 8); gc_w64(a, u); }

void gc_read(u32 a, void* dst, u32 len)        { memcpy(dst, gc_ptr(a, len), len); }
void gc_write(u32 a, const void* src, u32 len) { memcpy(gc_ptr(a, len), src, len); }

void gc_read_words(u32 a, u32* dst, u32 count)
{
    const u8* p = gc_ptr(a, count * 4);
    for (u32 i = 0; i < count; i++) dst[i] = gc_be32(p + 4 * i);
}

void gc_read_f32s(u32 a, f32* dst, u32 count)
{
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
    int ok = tmp && fseek(f, (long)a0, SEEK_SET) == 0 &&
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

int gc_rom_load(const char* path)
{
    if (!path) path = getenv("GC_ROM");
    if (!path) path = GC_ROM_DEFAULT_PATH;
    FILE* f = fopen(path, "rb");
    if (!f) return -1;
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

const u8* gc_rom_data(void) { return s_rom; }
u32 gc_rom_size(void) { return s_rom_size; }

static const u8* rom_at(u32 off, u32 len)
{
    if (!s_rom) gc_fatal("ROM read 0x%X before gc_rom_load()", off);
    if (off > s_rom_size || len > s_rom_size - off)
        gc_fatal("ROM read out of range: 0x%X+0x%X", off, len);
    return s_rom + off;
}
u8  gc_rom_r8 (u32 o) { return *rom_at(o, 1); }
u16 gc_rom_r16(u32 o) { return gc_be16(rom_at(o, 2)); }
u32 gc_rom_r32(u32 o) { return gc_be32(rom_at(o, 4)); }
f32 gc_rom_rf32(u32 o) { return gc_bef32(rom_at(o, 4)); }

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
    int ok = (d <= tol) && got == got;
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

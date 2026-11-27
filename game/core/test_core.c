/*
 * test_core — tests of the host platform layer.
 *
 * Covers typed accessors, endianness and the KSEG mapping on synthetic data; dump
 * de-swapping and byte-order detection on synthetic files in both orders (and on the
 * real dumps when present); the fixture round trip; the os* shims (queue FIFO, jam, full
 * and empty behaviour, event and VI retrace delivery, osGetCount, PI DMA from a mapped
 * file and from the ROM); the GC_STUB counters; the resources-folder manifest, named
 * cartridge reads, loud misses and the code guard. Checks against real files are
 * skipped when the files are missing.
 *
 * ROM: none (C helper)
 */
#include "core.h"
#include "test/rdram_mirror.h"   /* the memory image of the test and export tools (gc_r* / gc_w*, dumps, fixtures) */

#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

static char tmpdir[512];
static void tmp_path(char* out, size_t n, const char* name)
{
    snprintf(out, n, "%s/%s", tmpdir, name);
}

static void test_accessors(void)
{
    gc_rdram_clear();
    gc_w32(0x80001000, 0x11223344);
    GC_CHECK_U32(gc_r32(0x00001000), 0x11223344, "KSEG0 write, physical read");
    GC_CHECK_U32(gc_r32(0xA0001000), 0x11223344, "KSEG1 read");
    GC_CHECK_U32(gc_r8(0x80001000), 0x11, "big-endian byte 0");
    GC_CHECK_U32(gc_r16(0x80001002), 0x3344, "big-endian halfword");
    gc_wf32(0x80001004, 3.41f);
    GC_CHECK_U32(gc_r32(0x80001004), 0x405A3D71, "f32 3.41 stored as BE bits");
    GC_CHECK_FLOAT(gc_rf32(0x80001004), 3.41f, 0, "f32 round trip");
    gc_w16(0x80001008, 0xFFFE);
    GC_CHECK(gc_rs16(0x80001008) == -2, "s16 sign");
    gc_w64(0x80001010, 0x0102030405060708ull);
    GC_CHECK(gc_r64(0x80001010) == 0x0102030405060708ull, "u64 round trip");
    u32 w[2];
    gc_read_words(0x80001000, w, 2);
    GC_CHECK_U32(w[0], 0x11223344, "gc_read_words");
    GC_CHECK(gc_addr_valid(0x807FFFFC, 4) && !gc_addr_valid(0x807FFFFD, 4), "range check");
    GC_CHECK(osVirtualToPhysical(gc_ptr(0x80123456, 1)) == 0x123456, "osVirtualToPhysical");
}

static void test_dumps(void)
{
    /* synthetic 8 MB dump in both byte orders */
    gc_rdram_clear();
    gc_w32(0x80000400, GC_BOOT_ENTRY_WORD);
    gc_w32(0x8014A250, 0x801108D0);
    gc_wf32(0x8014A250 + 0x42C, 11.253f);
    char be[600], sw[600];
    tmp_path(be, sizeof be, "dump_be.bin");
    tmp_path(sw, sizeof sw, "dump_sw.bin");
    GC_CHECK(gc_rdram_save_slice(be, 0, GC_RDRAM_SIZE) == 0, "save BE dump");
    u8* copy = (u8*)malloc(GC_RDRAM_SIZE);
    memcpy(copy, gc_ptr(0, GC_RDRAM_SIZE), GC_RDRAM_SIZE);
    gc_deswap_words(copy, GC_RDRAM_SIZE);
    GC_CHECK_U32(gc_be32(copy + 0x400), 0x0380083Cu, "deswap reverses each word");
    FILE* f = fopen(sw, "wb");
    fwrite(copy, 1, GC_RDRAM_SIZE, f);
    fclose(f);
    gc_deswap_words(copy, GC_RDRAM_SIZE);
    GC_CHECK(memcmp(copy, gc_ptr(0, GC_RDRAM_SIZE), GC_RDRAM_SIZE) == 0, "deswap is an involution");
    free(copy);

    GC_CHECK(gc_dump_detect(be) == GC_DUMP_BIGENDIAN, "detect big-endian dump");
    GC_CHECK(gc_dump_detect(sw) == GC_DUMP_SWAPPED, "detect word-swapped dump");
    for (int pass = 0; pass < 2; pass++) {
        gc_rdram_clear();
        GC_CHECK(gc_rdram_load_dump(pass ? sw : be) == (long)GC_RDRAM_SIZE, "load dump");
        GC_CHECK_U32(gc_r32(0x8014A250), 0x801108D0, "dump word after load");
        GC_CHECK_FLOAT(gc_rf32(0x8014A67C), 11.253f, 0, "dump float after load");
    }
    u8 slice[6];
    GC_CHECK(gc_dump_read_slice(sw, 0x8014A251, slice, 6) == 0, "unaligned slice read");
    GC_CHECK(slice[0] == 0x11 && slice[1] == 0x08 && slice[2] == 0xD0, "slice bytes de-swapped");

    /* GCFX round trip */
    char fx[600];
    tmp_path(fx, sizeof fx, "t.gcfx");
    GcSlice s[2] = { { 0x8014A250, 0x808 }, { 0x80000400, 4 } };
    GC_CHECK(gc_fixture_save(fx, s, 2) == 0, "fixture save");
    gc_rdram_clear();
    GC_CHECK(gc_fixture_load(fx) == 2, "fixture load");
    GC_CHECK_FLOAT(gc_rf32(0x8014A67C), 11.253f, 0, "fixture content");
    remove(be); remove(sw); remove(fx);
}

static void test_os(void)
{
    OSMesg buf[3], m;
    OSMesgQueue q;
    osCreateMesgQueue(&q, buf, 3);
    GC_CHECK(MQ_IS_EMPTY(&q), "new queue empty");
    GC_CHECK(osRecvMesg(&q, &m, OS_MESG_NOBLOCK) == -1, "recv on empty -> -1");
    osSendMesg(&q, (OSMesg)(intptr_t)1, OS_MESG_NOBLOCK);
    osSendMesg(&q, (OSMesg)(intptr_t)2, OS_MESG_NOBLOCK);
    osJamMesg(&q, (OSMesg)(intptr_t)9, OS_MESG_NOBLOCK);
    GC_CHECK(MQ_IS_FULL(&q), "queue full");
    GC_CHECK(osSendMesg(&q, (OSMesg)(intptr_t)4, OS_MESG_NOBLOCK) == -1, "send on full -> -1");
    int order[3];
    for (int i = 0; i < 3; i++) { osRecvMesg(&q, &m, OS_MESG_NOBLOCK); order[i] = (int)(intptr_t)m; }
    GC_CHECK(order[0] == 9 && order[1] == 1 && order[2] == 2, "jam first, then FIFO");

    OSMesg vb[8];
    OSMesgQueue vq;
    osCreateMesgQueue(&vq, vb, 8);
    osViSetEvent(&vq, (OSMesg)(intptr_t)0x66, 2);
    u32 c0 = gc_vi_count();
    for (int i = 0; i < 6; i++) gc_vi_retrace();
    GC_CHECK(MQ_GET_COUNT(&vq) == 3, "VI event every 2nd retrace");
    GC_CHECK(gc_vi_count() - c0 == 6, "retrace counter");
    GC_CHECK(osGetCount() == gc_vi_count() * 781250u, "count = retraces * 46.875MHz/60");

    OSMesg eb[2];
    OSMesgQueue eq;
    osCreateMesgQueue(&eq, eb, 2);
    osSetEventMesg(OS_EVENT_SI, &eq, (OSMesg)(intptr_t)5);
    gc_post_event(OS_EVENT_SI);
    GC_CHECK(osRecvMesg(&eq, &m, OS_MESG_NOBLOCK) == 0 && (intptr_t)m == 5, "event delivered");

    /* PI DMA from a mapped extracted file */
    char asset[600];
    tmp_path(asset, sizeof asset, "asset.bin");
    FILE* f = fopen(asset, "wb");
    for (int i = 0; i < 64; i++) fputc(i, f);
    fclose(f);
    gc_pi_unmap_all();
    GC_CHECK(gc_pi_map_file(0x00B00000, 48, asset, 16) == 0, "map file");
    gc_rdram_clear();
    OSIoMesg io;
    OSMesg db[1];
    OSMesgQueue dq;
    osCreateMesgQueue(&dq, db, 1);
    GC_CHECK(osPiStartDma(&io, 0, OS_READ, 0x10B00004, gc_ptr(0x80200000, 8), 8, &dq) == 0, "osPiStartDma");
    GC_CHECK(gc_r8(0x80200000) == 20 && gc_r8(0x80200007) == 27, "DMA bytes = file[16+4..]");
    GC_CHECK(osRecvMesg(&dq, &m, OS_MESG_NOBLOCK) == 0 && m == (OSMesg)&io, "DMA completion msg");
    /* a KSEG1 cartridge address (0xB0xxxxxx, as MusyX passes
     * it) is the same cartridge byte: PI_CART_ADDR = (0xB0000000 | dev) &
     * 0x1FFFFFFF (ROM 0x8000DF14..DF24) -> ROM offset dev & 0x0FFFFFFF; the
     * message keeps the caller's devAddr */
    gc_w32(0x80200000, 0);
    GC_CHECK(osPiStartDma(&io, 0, OS_READ, 0xB0B00004, gc_ptr(0x80200000, 8), 8, &dq) == 0, "osPiStartDma 0xB0xxxxxx");
    GC_CHECK(gc_r8(0x80200000) == 20 && gc_r8(0x80200007) == 27, "DMA 0xB0B00004 = ROM 0x00B00004");
    GC_CHECK(io.devAddr == 0xB0B00004u, "DMA message keeps the original devAddr");
    GC_CHECK(osRecvMesg(&dq, &m, OS_MESG_NOBLOCK) == 0, "DMA completion msg (0xB0xxxxxx)");
    remove(asset);
    gc_pi_unmap_all();
}

static void test_ground_truth(void)
{
    if (gc_rom_load(NULL) != 0) {
        printf("SKIP: ROM not found (%s); ROM checks skipped\n", GC_ROM_DEFAULT_PATH);
    } else {
        GC_CHECK_U32(gc_rom_size(), GC_ROM_SIZE, "ROM size 12 MB");
        GC_CHECK(memcmp(gc_rom_data() + 0x20, "Rush 2049", 9) == 0, "ROM internal name");
        GC_CHECK_U32(gc_rom_r32(0x1000), GC_BOOT_ENTRY_WORD, "ROM[0x1000] boot entry word");
        gc_rdram_clear();
        /* a development tool's loaded ROM image is the last resort
         * after the manifest (test_resources left one open: 0x1000..0x1040 is
         * code there, so a read of it is refused even with the ROM loaded) */
        long r0 = gc_rom_image_reads();
        GC_CHECK(gc_pi_dma_to_rdram(0x2000, 0x80000400, 0x100) == 0, "PI DMA from ROM image (dev tool)");
        GC_CHECK_U32(gc_r32(0x80000404), gc_rom_r32(0x2004), "DMA'd ROM bytes");
        GC_CHECK(gc_rom_image_reads() > r0, "ROM-image reads are counted");
        if (gc_res_is_open()) GC_CHECK(gc_pi_dma_to_rdram(0x1000, 0x80000400, 0x10) != 0, "code range refused even with a ROM image");
    }
    const char* dumps[2] = { GC_DUMP_RACE_PATH, GC_DUMP_CARSELECT_PATH };
    for (int i = 0; i < 2; i++) {
        if (!gc_file_exists(dumps[i])) { printf("SKIP: %s missing\n", dumps[i]); continue; }
        gc_rdram_clear();
        GC_CHECK(gc_rdram_load_dump(dumps[i]) == (long)GC_RDRAM_SIZE, "load real dump");
        if (gc_rom_data()) {
            /* boot segment is copied verbatim: compare the first 0x2000 bytes */
            GC_CHECK(memcmp(gc_ptr(0x80000400, 0x2000), gc_rom_data() + 0x1000, 0x2000) == 0,
                     "RDRAM 0x80000400 == ROM 0x1000 (dump de-swapped correctly)");
        }
        /* OSThread @0x80034F00 is the 0x800992AC thread */
        GC_CHECK_U32(gc_r32(0x80034F04), 10, "thread 0x80034F00 priority 10");
        GC_CHECK_U32(gc_r32(0x80034F08), 0x801427A8, "thread blocked on queue 0x801427A8");
        GC_CHECK_U32(gc_r16(0x80034F10), 8, "thread state OS_STATE_WAITING");
        GC_CHECK_U32(gc_r32(0x80034F14), 10, "thread id 10");
        GC_CHECK_U32(gc_r32(0x80034F00 + 0x11C), 0x800072D8, "saved pc inside osRecvMesg");
        GC_CHECK_U32(gc_r32(0x801427A8 + 16), 128, "queue 0x801427A8 msgCount 128");
        GC_CHECK_U32(gc_r32(0x801427A8 + 20), 0x80142B70, "queue buffer 0x80142B70");
        /* the creating code: lui a2,0x800A / addiu a2,a2,-0x6D54 -> 0x800992AC */
        GC_CHECK_U32(gc_r32(0x800C8CA0), 0x3C06800A, "0x800C8CA0 lui a2,0x800A");
        GC_CHECK_U32(gc_r32(0x800C8CAC), 0x24C692AC, "0x800C8CAC addiu a2,a2,-0x6D54");
        GC_CHECK_U32(gc_r32(0x800C8CBC), 0x0C001BCC, "0x800C8CBC jal osCreateThread");
    }
}

/* GC_STUB counts every execution, cumulatively */
static void stub_site_a(void) { GC_STUB("test_core: stub site A (expected)"); }
static void stub_site_b(void) { GC_STUB("test_core: stub site B (expected)"); }
static void test_stubs(void)
{
    long t0 = gc_stub_total();
    for (int i = 0; i < 3; i++) stub_site_a();
    stub_site_b();
    GC_CHECK(gc_stub_total() - t0 == 4, "GC_STUB cumulative total counts every execution");
    long a = -1;
    for (const GcStubSite* st = gc_stub_sites(); st; st = st->next)
        if (strstr(st->why, "site A")) a = st->count;
    GC_CHECK(a == 3, "GC_STUB per-site count");
    gc_stub_frame_mark();
    GC_CHECK(gc_stub_frame_total() == 0, "new frame window starts at 0");
    stub_site_a();
    GC_CHECK(gc_stub_frame_total() == 1, "per-frame view counts this frame only");
    GC_CHECK(gc_stub_total() - t0 == 5, "frame mark does not reset the cumulative total");
}

/* v2 manifest, cartridge reads by name, loud misses, code guard */
static void test_resources(void)
{
    char dir[600], d2[700], p[800];
    tmp_path(dir, sizeof dir, "gc_res_test");
    snprintf(d2, sizeof d2, "%s/data", dir);
    mkdir(dir, 0755); mkdir(d2, 0755);
    snprintf(p, sizeof p, "%s/data/MANIFEST.txt", dir);
    FILE* f = fopen(p, "w");
    fputs("# rush2049-resources v1\n", f);
    fclose(f);
    GC_CHECK(gc_res_open(dir) == -2, "pre-074 manifest refused (-2)");
    f = fopen(p, "w");
    fputs("# rush2049-resources v2 (test)\n"
          "-\t-\t0x001000\tsegment\t0x40\t-\t0x80000400\tboot\tseg\t-\n"
          "-\t-\t0x001000\ttext\t0x20\t-\t0x80000400\tboot\tcode\t-\n"
          "sec.bin\t-\t0x001020\tdata\t0x20\t-\t0x80000420\tboot\tdata\t-\n"
          "r7.bin\t7\t0x100000\traw\t0x10\t-\t-\t-\traw res\t-\n"
          "r8.bin\t8\t0x200000\tlzss\t0x8\t-\t-\t-\tlz res\t0x5\n", f);
    fclose(f);
    snprintf(p, sizeof p, "%s/data/sec.bin", dir);
    f = fopen(p, "wb"); for (int i = 0; i < 0x20; i++) fputc(0xA0 + i, f); fclose(f);
    snprintf(p, sizeof p, "%s/data/r7.bin", dir);
    f = fopen(p, "wb"); for (int i = 0; i < 0x10; i++) fputc(i, f); fclose(f);
    GC_CHECK(gc_res_open(dir) == 0, "v2 manifest opens");
    int n = 0;
    gc_res_entries(&n);
    GC_CHECK(n == 5, "5 entries");
    const GcResEntry* e = gc_res_find(0x200000, NULL);
    GC_CHECK(e && e->id == 8 && !strcmp(e->kind, "lzss") && e->consumed == 5, "find lzss by rom, consumed column");
    e = gc_res_find_name("boot", "data", 0);
    GC_CHECK(e && e->linear && e->vram == 0x80000420u, "boot data section is linear");
    u8 b[8];
    GC_CHECK(gc_res_cart_read(0x100004, b, 4) == 0 && b[0] == 4 && b[3] == 7, "raw cartridge read by name");
    GC_CHECK(gc_res_cart_read(0x001024, b, 2) == 0 && b[0] == 0xA4, "boot data cartridge read");
    GC_CHECK(gc_res_cart_read(0x001004, b, 4) == -3, "code range -> -3 (not shipped)");
    GC_CHECK(gc_res_cart_read(0x300000, b, 4) == -1, "uncovered range -> -1");
    GC_CHECK(gc_res_cart_read(0x10000C, b, 8) == -1, "range running past the entry -> -1");
    /* gc_pi_read: manifest first; with no ROM image loaded a miss fails */
    if (!gc_rom_data()) {
        gc_rdram_clear();
        GC_CHECK(gc_pi_dma_to_rdram(0x100000, 0x80200000, 16) == 0 && gc_r8(0x8020000F) == 15, "PI DMA from the manifest");
        GC_CHECK(gc_pi_dma_to_rdram(0x300000, 0x80200000, 4) != 0, "PI DMA miss fails (no ROM image)");
    }
    /* code guard: a read of a protected code page stops the process (exit 86) */
    for (int k = 0; k < 3; k++) {
        fflush(NULL);
        pid_t c = fork();
        if (c == 0) {
            setenv("RUSH_GUARD_CODE", "1", 1);
            gc_rdram_init();
            gc_guard_add(0x80100000u, 0x20000u);
            if (k == 2) {          /* a store releases the span (memory reused), then reads pass */
                long b0 = gc_guard_protected_bytes();
                gc_rdram[0x108000] = 0x5A;
                _exit(b0 > 0 && gc_guard_protected_bytes() == 0 && gc_rdram[0x108000] == 0x5A ? 0 : 3);
            }
            volatile u8 x = k ? gc_rdram[0x140000] : gc_rdram[0x108000];
            (void)x;
            _exit(0);
        }
        int st = 0;
        waitpid(c, &st, 0);
        if (k == 0) GC_CHECK(WIFEXITED(st) && WEXITSTATUS(st) == 86, "code guard stops a read of code (exit 86)");
        else if (k == 1) GC_CHECK(WIFEXITED(st) && WEXITSTATUS(st) == 0, "code guard lets data reads through");
        else GC_CHECK(WIFEXITED(st) && WEXITSTATUS(st) == 0, "a store into code releases the span (memory reused)");
    }
}

int main(void)
{
    const char* t = getenv("TMPDIR");
    snprintf(tmpdir, sizeof tmpdir, "%s", t && *t ? t : "/tmp");
    size_t n = strlen(tmpdir);
    if (n > 1 && tmpdir[n - 1] == '/') tmpdir[n - 1] = 0;
    test_accessors();
    test_dumps();
    test_os();
    test_resources();
    test_ground_truth();
    test_stubs();
    return gc_test_summary("core");
}

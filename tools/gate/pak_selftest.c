/* tools/gate/pak_selftest.c — the Controller Pak / Rumble Pak library of the
 * host (game/boot/boot_pfs.c, libultra hand-ported from the ROM) against
 * the host accessory (boot_pak.c) through the PIF model of boot_os.c, called
 * through the typed entry points the game calls (osPfs*, osMotorInit, __osMotorAccess on an OSPfs).
 *
 *   pak_selftest WORKDIR      (exit 0 iff every check passed; WORKDIR gets the pak images)
 *
 * The SI is the platform's: __osSiRawStartDma moves the 64-byte block to the PIF model
 * (OS_WRITE) and runs it (OS_READ). Everything else (packets, CRCs, retries, the file system)
 * is the library's own code on typed objects. Each check prints PASS / FAIL;
 * the images are checked independently afterwards by tools/gate/mpk_check.py. */
#include "boot.h"
#include "boot_pfs.h"
#include "native/nat_platform.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int g_fail, g_pass;
#define CHECK(cond, ...) do { if (cond) { g_pass++; printf("PASS  "); } else { g_fail++; printf("FAIL  "); } printf(__VA_ARGS__); printf("\n"); } while (0)

static OSPfs g_pfs;                    /* the OSPfs the library keeps its state in */
static OSPfsState g_state;
static int32_t g_file_no;
static int32_t g_free_bytes;
static uint8_t g_name[16], g_ext[4];
static uint8_t g_buf[0x2000], g_buf2[0x2000];

static s32 init_pak(int ch)       { return osPfsInitPak(pfs_si_queue(), &g_pfs, ch); }
static s32 free_blocks(void)      { return osPfsFreeBlocks(&g_pfs, &g_free_bytes); }
static s32 alloc_file(u16 cc, u32 gc, s32 size) { return osPfsAllocateFile(&g_pfs, cc, gc, g_name, g_ext, size, &g_file_no); }
static s32 find_file(u16 cc, u32 gc) { return osPfsFindFile(&g_pfs, cc, gc, g_name, g_ext, &g_file_no); }
static s32 delete_file(u16 cc, u32 gc) { return osPfsDeleteFile(&g_pfs, cc, gc, g_name, g_ext); }
static s32 file_state(s32 n)      { return osPfsFileState(&g_pfs, n, &g_state); }
static s32 rw_file(s32 n, int flag, s32 off, s32 size, uint8_t *buf) { return osPfsReadWriteFile(&g_pfs, n, (uint8_t)flag, off, size, buf); }
static s32 repair_id(void)        { return osPfsRepairId(&g_pfs); }
static s32 checker(void)          { return osPfsChecker(&g_pfs); }
static s32 motor_init(int ch)     { return osMotorInit(pfs_si_queue(), &g_pfs, ch); }
static s32 motor(int on)          { return __osMotorAccess(&g_pfs, on); }

static void set_name(const char *n, const char *e)
{
    for (int i = 0; i < 16; i++) g_name[i] = (u8)(i < (int)strlen(n) ? n[i] : 0);
    for (int i = 0; i < 4; i++) g_ext[i] = (u8)(i < (int)strlen(e) ? e[i] : 0);
}
static int read_file(const char *p, u8 *img) { FILE *f = fopen(p, "rb"); if (!f) return -1; size_t n = fread(img, 1, 0x8000, f); fclose(f); return n == 0x8000 ? 0 : -1; }
static int write_file(const char *p, const u8 *img) { FILE *f = fopen(p, "wb"); if (!f) return -1; size_t n = fwrite(img, 1, 0x8000, f); fclose(f); return n == 0x8000 ? 0 : -1; }

int main(int argc, char **argv)
{
    if (argc < 2) { fprintf(stderr, "usage: pak_selftest WORKDIR\n"); return 2; }
    char p1[1024], p2[1024], p3[1024];
    snprintf(p1, sizeof p1, "%s/pak_a.mpk", argv[1]);
    snprintf(p2, sizeof p2, "%s/pak_b.mpk", argv[1]);
    snprintf(p3, sizeof p3, "%s/pak_c.mpk", argv[1]);
    remove(p1); remove(p2); remove(p3);
    const u16 CC = 0x3544; const u32 GC = 0x4E525545u;   /* arbitrary company / game codes */

    /* 1. no accessory */
    CHECK(init_pak(0) == 1, "no accessory: osPfsInitPak = PFS_ERR_NOPACK (1)");
    CHECK(motor_init(0) == 1, "no accessory: osMotorInit = PFS_ERR_NOPACK (1)");

    /* 2. a new pak (file created blank and formatted) */
    CHECK(boot_pak_insert(0, BOOT_PAK_MEM, p1) == 0, "insert Controller Pak A (new file)");
    boot_pak_power_on();                    /* inserted before power-on: no "changed" bit */
    s32 r = init_pak(0);
    CHECK(r == 0, "blank pak: osPfsInitPak = 0 (got %d)", r);
    CHECK((g_pfs.status & 1) && !(g_pfs.status & 2), "OSPfs status: INITIALIZED, not CORRUPTED (0x%X)", g_pfs.status);
    CHECK(g_pfs.banks == 1 && g_pfs.dir_size == 16 && g_pfs.inode_start_page == 5 && g_pfs.dir_table == 24,
          "geometry: banks 1, dir_size 16, inode_start_page 5, dir_table block 24");
    CHECK(free_blocks() == 0 && g_free_bytes == 123 * 256, "osPfsFreeBlocks = 123 pages (%d bytes)", g_free_bytes);
    CHECK(file_state(0) == 5, "empty directory: osPfsFileState(0) = PFS_ERR_INVALID (5)");
    CHECK(motor_init(0) == 11, "Controller Pak: osMotorInit = PFS_ERR_DEVICE (11)");
    CHECK(init_pak(0) == 0, "osPfsInitPak again after osMotorInit = 0");

    /* 3. create a note, write, read back */
    set_name("RUSH 2049", "A");
    r = alloc_file(CC, GC, 0x1A00);
    CHECK(r == 0 && g_file_no == 0, "osPfsAllocateFile(26 pages) = 0, file 0 (got %d, file %d)", r, g_file_no);
    CHECK(free_blocks() == 0 && g_free_bytes == 97 * 256, "free pages 123 -> 97 (%d bytes)", g_free_bytes);
    CHECK(find_file(CC, GC) == 0 && g_file_no == 0, "osPfsFindFile finds it (file %d)", g_file_no);
    r = file_state(0);
    CHECK(r == 0 && g_state.file_size == 0x1A00 && g_state.company_code == CC && g_state.game_code == GC && g_state.game_name[0] == 'R' && g_state.ext_name[0] == 'A',
          "osPfsFileState: size 0x1A00, codes, name, ext (ret %d, size 0x%X)", r, g_state.file_size);
    CHECK(rw_file(0, 0, 0, 32, g_buf2) == 6, "read before the first write: PFS_ERR_BAD_DATA (6, directory status not occupied)");
    for (u32 i = 0; i < 0x1A00; i++) g_buf[i] = (u8)(i * 7 + (i >> 8));
    CHECK(rw_file(0, 1, 0, 0x1A00, g_buf) == 0, "osPfsReadWriteFile(PFS_WRITE, 0x1A00 bytes) = 0");
    for (u32 i = 0; i < 0x1A00; i++) g_buf2[i] = 0;
    CHECK(rw_file(0, 0, 0, 0x1A00, g_buf2) == 0, "osPfsReadWriteFile(PFS_READ, 0x1A00 bytes) = 0");
    int same = 1; for (u32 i = 0; i < 0x1A00; i++) if (g_buf2[i] != g_buf[i]) { same = 0; break; }
    CHECK(same, "read back = written (0x1A00 bytes over 26 pages)");
    CHECK(rw_file(0, 0, 0x120, 0x40, g_buf2) == 0 && g_buf2[0] == g_buf[0x120] && g_buf2[0x3F] == g_buf[0x15F],
          "partial read at offset 0x120 (crosses a page) = the same bytes");
    CHECK(rw_file(0, 0, 3, 32, g_buf2) == 5 && rw_file(0, 0, 0, 33, g_buf2) == 5 && rw_file(16, 0, 0, 32, g_buf2) == 5, "unaligned offset / size, file 16: PFS_ERR_INVALID (5)");
    CHECK(alloc_file(CC, GC, 256) == 9, "the same note again: PFS_ERR_EXIST (9)");
    set_name("TOO BIG", "");
    CHECK(alloc_file(CC, GC, 98 * 256) == 7, "98 pages with 97 free: PFS_DATA_FULL (7)");

    /* 4. fill the directory */
    int ok = 1;
    for (int k = 1; k < 16; k++) { char nm[17]; snprintf(nm, sizeof nm, "NOTE %02d", k); set_name(nm, "B"); if (alloc_file(CC, GC, 256) != 0 || g_file_no != k) ok = 0; }
    CHECK(ok, "15 more one-page notes: files 1..15");
    set_name("SEVENTEEN", "");
    CHECK(alloc_file(CC, GC, 256) == 8, "17th note: PFS_DIR_FULL (8)");
    CHECK(free_blocks() == 0 && g_free_bytes == 82 * 256, "free pages 82 (%d bytes)", g_free_bytes);

    /* 5. delete */
    set_name("RUSH 2049", "A");
    CHECK(delete_file(CC, GC) == 0, "osPfsDeleteFile(RUSH 2049) = 0");
    CHECK(file_state(0) == 5, "deleted: osPfsFileState(0) = PFS_ERR_INVALID (5)");
    CHECK(free_blocks() == 0 && g_free_bytes == 108 * 256, "its 26 pages are free again (108)");
    CHECK(delete_file(CC, GC) == 5, "delete again: PFS_ERR_INVALID (5)");
    set_name("NOTE 07", "B");
    for (u32 i = 0; i < 256; i++) g_buf[i] = (u8)(0xA5 ^ i);
    CHECK(rw_file(7, 1, 0, 256, g_buf) == 0, "write note 7");
    CHECK(checker() == 0 && !(g_pfs.status & 2), "osPfsChecker on a sound pak = 0, not CORRUPTED");

    /* 6. the file holds the pak: pull it, put it back from the file */
    CHECK(boot_pak_insert(0, BOOT_PAK_NONE, NULL) == 0 && init_pak(0) == 1, "pak pulled: osPfsInitPak = NOPACK (1)");
    CHECK(boot_pak_insert(0, BOOT_PAK_MEM, p1) == 0, "pak A back in (from its file)");
    r = init_pak(0);
    CHECK(r == 2, "first call after the change: PFS_ERR_NEW_PACK (2, status bit 0x02) (got %d)", r);
    CHECK(init_pak(0) == 0, "osPfsInitPak = 0");
    set_name("NOTE 07", "B");
    CHECK(find_file(CC, GC) == 0 && g_file_no == 7, "note 7 is still there");
    CHECK(rw_file(7, 0, 0, 256, g_buf2) == 0 && g_buf2[5] == (0xA5 ^ 5) && g_buf2[255] == (0xA5 ^ 255), "and holds its data");

    /* 7. another pak in the same controller */
    CHECK(boot_pak_insert(0, BOOT_PAK_MEM, p2) == 0, "swap to Controller Pak B");
    CHECK(file_state(7) == 2, "the old OSPfs on the new pak: osPfsFileState = PFS_ERR_NEW_PACK (2)");
    CHECK(init_pak(0) == 2, "osPfsInitPak on B: PFS_ERR_NEW_PACK first (status bit 0x02)");
    CHECK(init_pak(0) == 0 && file_state(7) == 5, "osPfsInitPak on B = 0; B is empty");

    /* 8. a broken primary ID: osPfsInitPak takes a backup copy */
    u8 img[0x8000];
    CHECK(read_file(p1, img) == 0, "read pak A's image");
    img[0x20 + 4] ^= 0xFF;                 /* ID block 1 (primary copy): checksum no longer matches */
    CHECK(write_file(p3, img) == 0, "pak C = pak A with a broken primary ID");
    boot_pak_insert(0, BOOT_PAK_MEM, p3);
    init_pak(0);                            /* NEW_PACK */
    r = init_pak(0);
    CHECK(r == 0, "broken primary ID: osPfsInitPak = 0 (backup ID used) (got %d)", r);
    u8 img3[0x8000];
    read_file(p3, img3);
    CHECK(!memcmp(img3 + 0x20, img3 + 0x60, 32) && !memcmp(img3 + 0x20, img3 + 0x80, 32) && !memcmp(img3 + 0x20, img3 + 0xC0, 32) && !memcmp(img3 + 0x20, img + 0x60, 32),
          "all four ID copies equal again (written back to the pak)");
    CHECK(repair_id() == 0, "osPfsRepairId on an initialised pak = 0");

    /* 9. a broken chain: the checker drops the note */
    read_file(p3, img);
    int fixed_entry = 7;
    u32 de = 0x300 + 32u * (u32)fixed_entry;    /* directory entry 7: start_page -> a free page */
    img[de + 6] = 0; img[de + 7] = 100;
    write_file(p3, img);
    boot_pak_insert(0, BOOT_PAK_MEM, p3);
    init_pak(0);
    r = init_pak(0);
    CHECK(r == 0 && (g_pfs.status & 2), "note 7 points at a free page: osPfsInitPak = 0, status CORRUPTED (0x%X)", g_pfs.status);
    CHECK(file_state(7) == 5, "the checker removed note 7");
    read_file(p3, img3);
    int zero = 1; for (int i = 0; i < 32; i++) if (img3[de + (u32)i]) zero = 0;
    CHECK(zero, "its directory entry is zero on the pak");

    /* 10. every ID copy broken */
    read_file(p3, img);
    for (int b = 1; b <= 6; b++) if (b != 2 && b != 5) img[b * 32 + 4] ^= 0x5A;
    write_file(p3, img);
    boot_pak_insert(0, BOOT_PAK_MEM, p3);
    init_pak(0);
    r = init_pak(0);
    CHECK(r == 10 && (g_pfs.status & 4), "all four IDs broken: PFS_ERR_ID_FATAL (10), status ID_BROKEN (got %d, 0x%X)", r, g_pfs.status);
    r = repair_id();
    CHECK(r == 0, "osPfsRepairId writes a new ID (repair: bank count by write / read-back) (got %d)", r);
    read_file(p3, img3);
    CHECK(img3[0x20 + 0x1A] == 1 && (img3[0x20 + 0x19] & 1) && !memcmp(img3 + 0x20, img3 + 0xC0, 32), "new ID: 1 bank, formatted bit, four copies");
    CHECK(init_pak(0) == 0, "osPfsInitPak after the repair = 0");

    /* 11. Rumble Pak */
    boot_pak_insert(1, BOOT_PAK_RUMBLE, NULL);
    r = init_pak(1);
    CHECK(r == 2 || r == 11, "Rumble Pak: osPfsInitPak != 0 (%d)", r);
    r = init_pak(1);
    CHECK(r == 11, "Rumble Pak: osPfsInitPak = PFS_ERR_DEVICE (11) (got %d)", r);
    r = motor_init(1);
    CHECK(r == 0 && g_pfs.status == 8, "osMotorInit = 0, status MOTOR_INITIALIZED (got %d)", r);
    CHECK(motor(1) == 0 && boot_pak_motor(1) == 1, "osMotorStart (__osMotorAccess 1) = 0, motor on (CRC 0xEB answered)");
    CHECK(motor(0) == 0 && boot_pak_motor(1) == 0, "osMotorStop (__osMotorAccess 0) = 0, motor off");
    boot_pak_insert(1, BOOT_PAK_NONE, NULL);
    r = motor(1);
    CHECK(r == 0x80, "Rumble Pak pulled: __osMotorAccess = 0x80 (the raw no-answer bit, as libultra returns it) (got 0x%X)", r);

    /* the joybus traffic the checks caused */
    unsigned long rd, wr; boot_pak_counts(0, &rd, &wr);
    printf("INFO  controller 1: %lu block reads, %lu block writes\n", rd, wr);
    printf("%s pak_selftest: %d passed, %d failed\n", g_fail ? "FAIL" : "PASS", g_pass, g_fail);
    return g_fail ? 1 : 0;
}

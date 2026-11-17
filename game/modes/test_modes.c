/*
 * test_modes — tests of the stunt, ghost and controller pak ports.
 *
 * Replays recorded ground truth through the C: stunt_award against recorded ROM
 * results (and a live landing from an emulator run), the wheelie and endo detectors,
 * ghost_frame in record and playback (plus a live ghost-race dump), the pak leaf
 * functions (pak_str_encode, pak_dirty_mark, pak_dirty_next, pak_err_map) and the host
 * reader against an emulator-written .mpk image.
 *
 * ROM: none (C helper)
 */
#include <stdio.h>
#include <stdlib.h>
#include "stunt.h"
#include "pak.h"
#include "ghost.h"

static unsigned char* slurp(const char* path, long* n)
{
    FILE* f = fopen(path, "rb"); unsigned char* b; if (!f) return NULL;
    fseek(f, 0, SEEK_END); *n = ftell(f); fseek(f, 0, SEEK_SET);
    b = (unsigned char*)malloc((size_t)*n);
    if (fread(b, 1, (size_t)*n, f) != (size_t)*n) { fclose(f); free(b); return NULL; }
    fclose(f); return b;
}

static int test_stunt(const char* dir)
{
    char path[1024]; long n; unsigned char* b; u32 cnt, k; int fails = 0;
    snprintf(path, sizeof path, "%s/stunt_award_cases.bin", dir);
    b = slurp(path, &n);
    if (!b) { printf("FAIL: missing %s\n", path); return 1; }
    if (memcmp(b, "STNT", 4)) { printf("FAIL: bad magic\n"); return 1; }
    cnt = gc_be32(b + 4);
    for (k = 0; k < cnt; k++) {
        const unsigned char* c = b + 8 + k * (16 + 2 * 0x78 + 2 * 0x7C);
        u32 p = gc_be32(c); s32 t = (s32)gc_be32(c + 4);
        const unsigned char *ri = c + 16, *di = ri + 0x78, *ro = di + 0x7C, *dout = ro + 0x78;
        u32 ra = STUNT_REC_ADDR(p), da = STUNT_DET_BASE + p * STUNT_DET_STRIDE;
        g_stunt_stale_points = (s32)gc_be32(c + 8);
        gc_w32(STUNT_CLOCK_ADDR, gc_be32(c + 12));
        gc_write(ra, ri, 0x78); gc_write(da, di, 0x7C);
        stunt_award((s32)p, t);
        if (memcmp(gc_ptr(ra, 0x78), ro, 0x78) || memcmp(gc_ptr(da, 0x7C), dout, 0x7C)) {
            if (fails < 5) {
                int i; printf("  mismatch case %u (player %u type %d)\n", k, p, t);
                for (i = 0; i < 0x78; i++) if (gc_ptr(ra, 0x78)[i] != ro[i])
                    printf("    rec+0x%02X got %02X want %02X\n", i, gc_ptr(ra, 0x78)[i], ro[i]);
            }
            fails++;
        }
    }
    printf("%s: stunt_award 0x800C1B60 vs ROM code: %u cases, %d mismatches\n",
           fails ? "FAIL" : "PASS", cnt, fails);
    free(b);
    return fails != 0;
}

static int test_stunt_live(const char* dir)
{
    char path[1024]; long n; unsigned char* b; int ok;
    snprintf(path, sizeof path, "%s/stunt_land_live.bin", dir);
    b = slurp(path, &n);
    if (!b || n != 4 + 2 * (0x1E0 + 0x1F0) + 4 || memcmp(b, "LIVE", 4)) { printf("FAIL: %s\n", path); return 1; }
    gc_write(STUNT_REC_BASE, b + 4, 0x1E0);
    gc_write(STUNT_DET_BASE, b + 4 + 0x1E0, 0x1F0);
    gc_write(STUNT_CLOCK_ADDR, b + 4 + 0x1E0 + 0x1F0, 4);
    stunt_award(0, STUNT_LAND);
    ok = !memcmp(gc_ptr(STUNT_REC_BASE, 0x1E0), b + 8 + 0x3D0, 0x1E0) &&
         !memcmp(gc_ptr(STUNT_DET_BASE, 0x1F0), b + 8 + 0x3D0 + 0x1E0, 0x1F0);
    printf("%s: stunt_award live landing (emulator bp 0x800C1C70 -> 0x800C1FF4): best=%d total=%d\n",
           ok ? "PASS" : "FAIL", gc_rs32(STUNT_REC_BASE + SR_BEST), gc_rs32(STUNT_REC_BASE + SR_TOTAL));
    free(b);
    return !ok;
}

static int test_stunt_detect(const char* dir)
{
    char path[1024]; long n; unsigned char* b; u32 cnt, k; int fails[2] = {0, 0}, tot[2] = {0, 0}, awarded = 0;
    const u32 csz = 24 + 16 + 2 * 0x78 + 2 * 0x7C;
    snprintf(path, sizeof path, "%s/stunt_detect_cases.bin", dir);
    b = slurp(path, &n);
    if (!b || memcmp(b, "STDT", 4)) { printf("FAIL: %s\n", path); return 1; }
    cnt = gc_be32(b + 4);
    for (k = 0; k < cnt; k++) {
        const unsigned char* c = b + 8 + k * csz;
        u32 fn = gc_be32(c), p = gc_be32(c + 4), i;
        const unsigned char *ri = c + 40, *di = ri + 0x78, *ro = di + 0x7C, *dout = ro + 0x78;
        u32 ra = STUNT_REC_ADDR(p), da = STUNT_DET_BASE + p * STUNT_DET_STRIDE;
        gc_w32(STUNT_G_MODE_ADDR, gc_be32(c + 8)); gc_w32(STUNT_G_F728_ADDR, gc_be32(c + 12));
        gc_w32(STUNT_G_F730_ADDR, gc_be32(c + 16)); gc_w32(STUNT_CLOCK_ADDR, gc_be32(c + 20));
        for (i = 0; i < 4; i++) gc_w32(STUNT_CAR_BASE + p * STUNT_CAR_STRIDE + 0x5EC + 4 * i, gc_be32(c + 24 + 4 * i));
        gc_write(ra, ri, 0x78); gc_write(da, di, 0x7C);
        if (fn == 0) stunt_detect_wheelie((s32)p); else stunt_detect_endo((s32)p);
        tot[fn & 1]++;
        if (memcmp(ri, ro, 0x78)) awarded++;
        if (memcmp(gc_ptr(ra, 0x78), ro, 0x78) || memcmp(gc_ptr(da, 0x7C), dout, 0x7C)) fails[fn & 1]++;
    }
    printf("%s: stunt_detect_wheelie 0x800C2004 vs ROM code: %d cases, %d mismatches\n", fails[0] ? "FAIL" : "PASS", tot[0], fails[0]);
    printf("%s: stunt_detect_endo    0x800C220C vs ROM code: %d cases, %d mismatches (%d cases paid awards)\n", fails[1] ? "FAIL" : "PASS", tot[1], fails[1], awarded);
    free(b);
    return fails[0] || fails[1];
}

/* ---- ghost ---- */
static int test_ghost(const char* dir)
{
    char path[1024]; long n; unsigned char* b; u32 cnt, k; int fails = 0, rec = 0, play = 0;
    const u32 P = 0x807F1000u, T9 = 0x807F1040u, T0 = 0x807F10C0u, GR = 0x807F1100u, BUF = 0x807F2000u, DTO = 0x807F1300u;
    snprintf(path, sizeof path, "%s/ghost_frame_cases.bin", dir);
    b = slurp(path, &n);
    if (!b || memcmp(b, "GHST", 4)) { printf("FAIL: %s\n", path); return 1; }
    cnt = gc_be32(b + 4);
    for (k = 0; k < cnt; k++) {
        const unsigned char* c = b + 8 + k * 172;
        u32 car = gc_be32(c), cap = gc_be32(c + 12), cb = GHOST_CAR_BASE + car * GHOST_CAR_STRIDE, i, s;
        s8 mode = (s8)c[4]; s32 r;
        const unsigned char* o = c + 92;
        for (i = 0; i < 8; i++) gc_w32(GHOST_SLOT_TABLE + 4 * i, 0);
        gc_w8(GHOST_DISABLE_FLAG, c[5]);
        gc_w32(GHOST_SLOT_TABLE + 4 * car, c[7] ? 0 : P); gc_w32(P, T9); gc_w32(T9 + 0x28, T0); gc_w32(T0, GR);
        gc_w8(GR + 5, (u8)mode); gc_w32(GR + 0x34, gc_be32(c + 16)); gc_w32(GR + 0x4C, BUF);
        gc_w32(GR + 0x50, gc_be32(c + 8)); gc_w32(GR + 0x54, cap);
        gc_w32(GHOST_DT_ADDR, gc_be32(c + 20)); gc_w32(GHOST_FRAMECOUNT, gc_be32(c + 24));
        gc_w8(GHOST_NOREC_BASE + car * 0x3B8u, c[6]);
        for (i = 0; i < 3; i++) gc_w8(cb + 0x730 + i, c[28 + i]);
        gc_w32(cb + 0x720, gc_be32(c + 32)); gc_w32(cb + 0x728, gc_be32(c + 36)); gc_w32(cb + 0x72C, gc_be32(c + 40));
        for (s = 0; s < 3; s++) gc_write(BUF + s * cap, c + 44 + s * 16, cap);
        gc_w32(DTO, 0xDEADBEEFu);
        r = ghost_frame((s32)car, DTO);
        if (mode < 0) rec++; else if (mode > 0) play++;
        {
            int bad = r != (s32)gc_be32(o) || gc_r32(DTO) != gc_be32(o + 4) ||
                      memcmp(gc_ptr(cb + 0x720, 0x14), o + 8, 0x14) || gc_r32(GR + 0x50) != gc_be32(o + 28);
            for (s = 0; s < 3; s++) bad |= memcmp(gc_ptr(BUF + s * cap, cap), o + 32 + s * 16, cap) != 0;
            if (bad) {
                if (fails < 3) {
                    printf("  ghost mismatch case %u mode %d car %u idx %u cap %u ret %d/%d dt %08X/%08X idx_out %u/%u\n", k, mode, car,
                           gc_be32(c + 8), cap, r, (s32)gc_be32(o), gc_r32(DTO), gc_be32(o + 4), gc_r32(GR + 0x50), gc_be32(o + 28));
                    for (i = 0; i < 0x14; i++) if (gc_ptr(cb + 0x720, 0x14)[i] != o[8 + i]) printf("    car+0x%X got %02X want %02X\n", 0x720 + i, gc_ptr(cb + 0x720, 0x14)[i], o[8 + i]);
                    for (s = 0; s < 3; s++) for (i = 0; i < cap; i++) if (gc_r8(BUF + s * cap + i) != o[32 + s * 16 + i]) printf("    stream%u[%u] got %02X want %02X\n", s, i, gc_r8(BUF + s * cap + i), o[32 + s * 16 + i]);
                }
                fails++;
            }
        }
    }
    printf("%s: ghost_frame 0x800E5D64 vs ROM code: %u cases (%d record, %d playback), %d mismatches\n",
           fails ? "FAIL" : "PASS", cnt, rec, play, fails);
    free(b);
    /* live: re-encode the last recorded frame of a real ghost race from the car state */
    snprintf(path, sizeof path, "%s/ghost_live_gh10.gcfx", dir);
    if (gc_fixture_load(path) < 0) { printf("FAIL: %s\n", path); return 1; }
    {
        u32 gr = ghost_record_addr(0), idx = gc_r32(gr + 0x50), cap = gc_r32(gr + 0x54), buf = gc_r32(gr + 0x4C);
        u8 want[3], got[3]; int ok; u32 s;
        for (s = 0; s < 3; s++) want[s] = gc_r8(buf + s * cap + idx - 1);
        gc_w32(gr + 0x50, idx - 1);
        ghost_frame(0, 0x807F1300u);
        for (s = 0; s < 3; s++) got[s] = gc_r8(buf + s * cap + idx - 1);
        ok = !memcmp(want, got, 3) && gc_r32(gr + 0x50) == idx && cap == 0x3714u && gc_rs8(gr + 5) < 0;
        printf("%s: ghost live (emulator GHOST RACE dump): frame %u bytes %02X %02X %02X re-encoded from car 0 state, cap %u\n",
               ok ? "PASS" : "FAIL", idx - 1, want[0], want[1], want[2], cap);
        if (!ok) fails++;
    }
    return fails != 0;
}

/* ---- pak ---- */
#define T_SRC 0x807F0000u
#define T_DST 0x807F0100u
#define T_H   0x807F0200u
#define T_OBJ 0x807F0210u
#define T_PP  0x807F0280u
#define T_BUF 0x807E0000u
#define T_OUT 0x807F0300u

static int test_pak_leaf(const char* dir)
{
    char path[1024]; long n; unsigned char *b, *c; u32 k, cnt; int fe = 0, fm = 0, fn = 0, fr = 0;
    snprintf(path, sizeof path, "%s/pak_create_ram.gcfx", dir);
    if (gc_fixture_load(path) < 0) { printf("FAIL: %s\n", path); return 1; }
    snprintf(path, sizeof path, "%s/pak_leaf_cases.bin", dir);
    b = slurp(path, &n);
    if (!b || memcmp(b, "PAKF", 4)) { printf("FAIL: %s\n", path); return 1; }
    c = b + 4;
    cnt = gc_be32(c); c += 4;
    for (k = 0; k < cnt; k++, c += 4 + 64 + 256) {
        u32 i;
        gc_write(T_SRC, c + 4, 64);
        for (i = 0; i < 256; i++) gc_w8(T_DST + i, (u8)(i * 37 + 11));
        pak_str_encode(T_DST, T_SRC, (s32)gc_be32(c));
        if (memcmp(gc_ptr(T_DST, 256), c + 68, 256)) fe++;
    }
    printf("%s: pak_str_encode 0x800A150C vs ROM code: %u cases, %d mismatches\n", fe ? "FAIL" : "PASS", cnt, fe);
    cnt = gc_be32(c); c += 4;
    for (k = 0; k < cnt; k++, c += 16 + 0x200) {
        u32 size = gc_be32(c); s32 off = (s32)gc_be32(c + 4);
        gc_w32(T_H, T_OBJ); gc_w32(T_OBJ + 0x48, T_PP); gc_w32(T_PP, T_BUF); gc_w32(T_OBJ + 0x40, size);
        gc_write(T_BUF + size, c + 16, 0x100);
        pak_dirty_mark(T_H, T_BUF + (u32)off, gc_be32(c + 8), (s32)gc_be32(c + 12));
        if (memcmp(gc_ptr(T_BUF + size, 0x100), c + 16 + 0x100, 0x100)) fm++;
    }
    printf("%s: pak_dirty_mark 0x800A1DD4 vs ROM code: %u cases, %d mismatches\n", fm ? "FAIL" : "PASS", cnt, fm);
    cnt = gc_be32(c); c += 4;
    for (k = 0; k < cnt; k++, c += 20 + 48 + 4 + 12) {
        u32 size = gc_be32(c), port = gc_be32(c + 4), fil = gc_be32(c + 8), nb = gc_be32(c + 12), nul = gc_be32(c + 16);
        u32 slot = PAK_STATE_BASE + port * PAK_STATE_STRIDE + fil * PAK_SLOT_STRIDE; s32 r; u32 i;
        gc_w32(T_H, T_OBJ); gc_w32(T_OBJ + 0x48, nul ? 0 : T_PP); gc_w32(T_PP, T_BUF); gc_w32(T_OBJ + 0x40, size);
        gc_w8(T_OBJ + 0x10, (u8)port); gc_w8(T_OBJ + 0x11, (u8)fil); gc_w16(slot + 0x88, (u16)nb);
        gc_write(T_BUF + size, c + 20, 48);
        for (i = 0; i < 12; i++) gc_w8(T_OUT + i, 0xAA);
        r = pak_dirty_next(T_H, T_OUT, T_OUT + 4, T_OUT + 8);
        if (r != (s32)gc_be32(c + 68) || memcmp(gc_ptr(T_OUT, 12), c + 72, 12)) fn++;
    }
    printf("%s: pak_dirty_next 0x800A1C6C vs ROM code: %u cases, %d mismatches\n", fn ? "FAIL" : "PASS", cnt, fn);
    cnt = gc_be32(c); c += 4;
    for (k = 0; k < cnt; k++, c += 8)
        if (pak_err_map((s32)gc_be32(c)) != (s32)gc_be32(c + 4)) fr++;
    printf("%s: pak_err_map 0x800A1E94 vs ROM code: %u inputs, %d mismatches\n", fr ? "FAIL" : "PASS", cnt, fr);
    free(b);
    return fe || fm || fn || fr;
}

static int test_pak_image(const char* dir)
{
    char path[1024]; long n, got; unsigned char* pak; PakDirEntry e[16]; int ne, fails = 0;
    u8 name[16], ext[4], data[0x1000]; u32 slot;
    snprintf(path, sizeof path, "%s/pak_create_ram.gcfx", dir);
    if (gc_fixture_load(path) < 0) { printf("FAIL: %s\n", path); return 1; }
    snprintf(path, sizeof path, "%s/pak_create.mpk0", dir);
    pak = slurp(path, &n);
    if (!pak || n != 0x8000) { printf("FAIL: %s\n", path); return 1; }
    ne = pak_pfs_list(pak, e, 16);
    pak_encode_host("RUSH2049ABC", name, 16);
    pak_encode_host("P", ext, 4);
#define PCHK(c, m) do { if (!(c)) { printf("  mismatch: %s\n", m); fails++; } } while (0)
    PCHK(ne == 1, "exactly one note on the pak");
    if (ne == 1) {
        PCHK(e[0].game_code == PAK_GAME_CODE, "game code NRUE");
        PCHK(e[0].company_code == PAK_COMPANY_CODE, "company 5D");
        PCHK(!memcmp(e[0].game_name, name, 16), "game_name == pak_encode(\"RUSH2049\"+player name)");
        PCHK(!memcmp(e[0].ext_name, ext, 4), "ext_name == pak_encode(\"P\")");
        PCHK(e[0].npages * 256 == (int)PAK_PLAYER_NOTE_BYTES, "9 pages");
        got = pak_pfs_read(pak, &e[0], data, sizeof data);
        PCHK(got == (long)PAK_PLAYER_NOTE_BYTES && !memcmp(data, gc_ptr(0x8028A580u, 0x900), 0x900),
             "note bytes == game RAM cache image @0x8028A580");
        slot = PAK_STATE_BASE + 0x84;   /* port 0, file slot 0 */
        PCHK(gc_r32(slot + 0x08) == PAK_PLAYER_NOTE_BYTES && gc_r32(slot + 0x0C) == PAK_GAME_CODE &&
             gc_r16(slot + 0x10) == PAK_COMPANY_CODE && !memcmp(gc_ptr(slot + 0x12, 4), ext, 4) &&
             !memcmp(gc_ptr(slot + 0x16, 16), name, 16), "pak state slot holds osPfsFileState of the note");
        PCHK(gc_r16(slot + 0x04) == PAK_PLAYER_NOTE_BYTES / 32 / 8, "dirty bitmap length = blocks/8");
    }
    printf("%s: pak note layout vs emulator-written .mpk + RAM (%d checks failed)\n", fails ? "FAIL" : "PASS", fails);
    free(pak);
    return fails != 0;
}

int main(int argc, char** argv)
{
    const char* dir = argc > 1 ? argv[1] : "fixtures";
    int rc = 0;
    gc_rdram_init();
    rc |= test_stunt(dir);
    rc |= test_stunt_live(dir);
    rc |= test_stunt_detect(dir);
    rc |= test_ghost(dir);
    rc |= test_pak_leaf(dir);
    rc |= test_pak_image(dir);
    return rc;
}

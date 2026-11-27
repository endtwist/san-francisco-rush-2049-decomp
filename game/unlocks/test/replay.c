/* game/unlocks/test/replay.c — emulator-capture replay + static ROM checks.
 *
 * Part A (ROM,  A.2: the ROM is the only asset source):
 *   inflate the gamecode (ROM 0xB0CB10, raw deflate -> 0x80086A50), the ovl1
 *   front-end (ROM 0xB5C534 -> 0x8038A400) and the English string table
 *   (res000, ROM 0x2F4E0) straight from the .z64, then
 *   - the 22 cheat-code records (ovl1 0x803B3460, 0xA4 each) decoded by the
 *     same field layout cheats.c uses must equal the table in references/unlocks-and-cheats.md;
 *   - the ROM bytes of the code table must equal the oracle fixture's bytes
 *     (fixtures/base_carselect.gcfx.gz is a genuine load of the ROM);
 *   - the 21 cheat labels and the 28 part names occur in the string table in
 *     the index order the C / docs use;
 *   - the developer-name backdoor string at 0x801211CC is "000F1CC5 EJK";
 *   - the transmission gear-ratio table 0x80110EC0 has 8 rows (= 8
 *     transmissions) with the references/unlocks-and-cheats.md values.
 *   ROM missing -> loud SKIP of part A only.
 *
 * Part B (emulator): a real mupen64plus session (tools/unlocks/emu,
 *   cheats_script.txt) entered the CHEATS-menu code on the main menu, opened
 *   CHEATS, entered the codes of items 0, 6, 14, 20 and toggled them.
 *   fixtures/emu_cheats.trace.gz = per-frame words logged by the harness
 *   (inputs + cheat state); fixtures/emu_s0*.gcfx.gz = RDRAM slices dumped
 *   at the script's checkpoints. The C (unl_main_menu_code_tail /
 *   unl_cheats_screen) is fed the logged inputs frame by frame from the s01 /
 *   s04 state; after every frame its cheat state must equal the logged words,
 *   and at the end every byte of the s02 / s05 slices it can write must match.
 */
#include "unlocks.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <zlib.h>
#include "../../core/test/rdram_mirror.h"   /* the memory image of the test and export tools (gc_r* / gc_w*, dumps, fixtures) */

static int g_fail;
#define CHECK(cond, ...) do { if (!(cond)) { g_fail++; printf("  FAIL: " __VA_ARGS__); printf("\n"); } } while (0)

/* ------------------------------------------------------------------ ROM -- */
static u8 *inflate_raw(const u8 *src, u32 len, u32 *outlen)
{
    u32 cap = 1u << 20;
    u8 *out = malloc(cap);
    z_stream z; memset(&z, 0, sizeof z);
    if (inflateInit2(&z, -15) != Z_OK) return NULL;
    z.next_in = (Bytef *)src; z.avail_in = len;
    for (;;) {
        z.next_out = out + z.total_out; z.avail_out = cap - (u32)z.total_out;
        int r = inflate(&z, Z_NO_FLUSH);
        if (r == Z_STREAM_END) break;
        if (r != Z_OK && r != Z_BUF_ERROR) { inflateEnd(&z); free(out); return NULL; }
        if (z.avail_out == 0) { cap *= 2; out = realloc(out, cap); }
        else if (r == Z_BUF_ERROR) { inflateEnd(&z); free(out); return NULL; }
    }
    *outlen = (u32)z.total_out;
    inflateEnd(&z);
    return out;
}

static const char *k_btn[] = { "START", "A", "B", 0, 0, 0, 0, "Z", "L", "R", "DU", "DD", "DL", "DR", "CU", "CD", "CL", "CR" };
static void btns(u32 v, char *o)
{
    o[0] = 0;
    for (int b = 0; b < 18; b++)
        if ((v >> b) & 1u) { if (o[0]) strcat(o, "+"); strcat(o, k_btn[b] ? k_btn[b] : "?"); }
    if (!o[0]) strcpy(o, "-");
}
/* decode one record (same layout as unl_cheat_code_step: u8 len, hold[] @+4,
 * press[] @+0x54) into "hold L Z , hold R Z , ..." */
static void decode_rec(const u8 *r, char *out)
{
    out[0] = 0;
    u32 n = r[0];
    for (u32 i = 0; i < n; i++) {
        u32 h = gc_be32(r + 4 + i * 4), p = gc_be32(r + 0x54 + i * 4);
        char hb[96], pb[96];
        btns(h, hb); btns(p, pb);
        if (i) strcat(out, " , ");
        if (h) { strcat(out, "hold "); strcat(out, hb); strcat(out, " "); }
        strcat(out, pb);
    }
}
/* references/unlocks-and-cheats.md table (cheat index -> code); 21 = CHEATS-menu code */
static const char *k_codes[22] = {
    "hold L Z , hold R Z , hold L Z , hold R Z",
    "hold Z CD , hold L CL , hold R CU , hold Z CR",
    "hold L+R Z , hold CD+CL Z , hold CU+CL Z , hold CU+CR Z",
    "hold L+R CR , hold L+R CL , hold L+R CU , hold L+R CD , hold L+R Z",
    "CL , CU , CR , CD , Z , L , R , Z , Z",
    "Z , hold L+R Z , CD , hold L+R CD , CU , CU , CU",
    "CR , L , R , R , L , hold CD+CL Z",
    "CU , CD , CL , CR , L , R , Z",
    "CR , CR , hold L+R CL , CL , CL , hold L+R CR",
    "CD , CD , hold L+R CU , CU , CU , hold L+R CD",
    "Z , Z , Z , L , R , CU , CU , CL , CR , CD",
    "hold R CD , hold L CU , hold R CL , hold L CR",
    "hold R CR , hold R CU , hold R CL , hold R CD , hold L CD , hold L CL , hold L CU , hold L CR",
    "Z , Z , Z , CD , CD , CD , CL , CL , CL , CR , CU , CL , CD",
    "CL , CL , CL , CU , CU , CU , CR , CR , CR , CD , CD , CD , hold L+R+CU+CD+CL+CR Z",
    "hold L+R+CU+CR Z , hold L+R+CD+CL Z , hold L+R+CU+CL Z , hold L+R+CD+CR Z",
    "hold L+R Z , CD , CU , CL , CR , hold L+R Z",
    "hold Z CD , hold Z CR , hold Z CU , hold Z CL , hold Z R , hold Z L",
    "CL , CL , hold L+R CR",
    "hold Z+CD+CL R , hold Z+CU+CR L , Z , Z , Z",
    "hold CU+CR L , hold CD+CL R , CR , CL , CR , CL",
    "hold L+R+CU+CR Z",
};
static const char *k_cheat_names[21] = {
    "CAR COLLISIONS", "CONE MINES", "CAR MINES", "TRACK ORIENTATION", "AUTO-ABORT", "SUPER SPEED",
    "INVINCIBLE", "INVISIBLE CAR", "INVISIBLE TRACK", "BRAKES", "SUPER TIRES", "MASS", "SUICIDE MODE",
    "BATTLE PAINT SHOP", "ALL CARS", "ALL TRACKS", "ALL PARTS", "RESURRECT IN PLACE", "FRAME SCALE",
    "TIRE SCALING", "FOG COLOR",
};
static const char *k_parts[28] = {
    "AUTOMATIC", "MANUAL", "SPORT AUTO", "SPORT MAN.", "PRO AUTO", "PRO MAN.", "BATTLE", "BATTLE MAN.",
    "3.2L HP V6", "TURBO 350", "6.2L V8", "5.0L HP V6", "TURBO 400", "7.0L V8", "6.5L HP V8", "TURBO 500", "8.0L V10",
    "RADIALS", "SLICKS", "PRO SLICKS", "ALL TERRAIN", "OFF ROAD",
    "LIGHT", "STANDARD", "HEAVY", "LT. ALLOY", "STD. ALLOY", "HVY. ALLOY",
};
/* find NUL-terminated strings in order; returns how many matched in sequence */
static int strings_in_order(const u8 *buf, u32 len, const char *const *names, int n)
{
    u32 pos = 0;
    for (int i = 0; i < n; i++) {
        size_t L = strlen(names[i]) + 1;
        u32 j = pos;
        for (; j + L <= len; j++)
            if ((j == 0 || buf[j - 1] == 0) && memcmp(buf + j, names[i], L) == 0) break;
        if (j + L > len) { printf("  string not found in order: \"%s\"\n", names[i]); return i; }
        pos = j + (u32)L;
    }
    return n;
}

static int load_gcfx_gz(const char *path, int apply, u8 *dst_img /* 8MB or NULL */)
{
    gzFile f = gzopen(path, "rb");
    if (!f) return -1;
    u8 hdr[12];
    if (gzread(f, hdr, 12) != 12 || memcmp(hdr, "GCFX", 4)) { gzclose(f); return -1; }
    u32 n = gc_be32(hdr + 8);
    for (u32 i = 0; i < n; i++) {
        u8 h[8];
        if (gzread(f, h, 8) != 8) { gzclose(f); return -1; }
        u32 a = gc_be32(h), len = gc_be32(h + 4);
        u8 *dst = apply ? gc_ptr(a, len) : dst_img + (a & 0x7FFFFFu);
        if (gzread(f, dst, len) != (int)len) { gzclose(f); return -1; }
    }
    gzclose(f);
    return (int)n;
}

static void part_a(const char *fixdir)
{
    const char *cands[] = { getenv("GC_ROM"), GC_ROM_DEFAULT_PATH,
                            "/Users/joshuagross/Source/rush-2149-rebuild/San Francisco Rush 2049 (USA).z64" };
    int ok = -1;
    for (int i = 0; i < 3 && ok != 0; i++) if (cands[i] && gc_file_exists(cands[i])) ok = gc_rom_load(cands[i]);
    if (ok != 0) { printf("SKIP unlocks_rom: ROM not found (set GC_ROM); static ROM checks NOT run\n"); return; }
    const u8 *rom = gc_rom_data();
    int f0 = g_fail;
    u32 nmain = 0, novl = 0, nstr = 0;
    u8 *mainc = inflate_raw(rom + 0xB0CB10u, 0xB5C534u - 0xB0CB10u, &nmain);
    u8 *ovl = inflate_raw(rom + 0xB5C534u, 0xB6FEC4u - 0xB5C534u, &novl);
    u8 *str = inflate_raw(rom + 0x2F4E0u, 0x30A51u - 0x2F4E0u, &nstr);
    CHECK(mainc && nmain == 647072u, "gamecode inflate (%u bytes)", nmain);
    CHECK(ovl && novl == 194128u, "ovl1 inflate (%u bytes)", novl);
    CHECK(str && nstr == 11938u, "res000 inflate (%u bytes)", nstr);
    if (!mainc || !ovl || !str) { printf("FAIL unlocks_rom: inflate\n"); return; }

    /* cheat-code table from ROM */
    u32 tab = UNL_CODE_TABLE - GC_OVL_VRAM;
    int nmatch = 0;
    for (int k = 0; k < 22; k++) {
        char buf[1024];
        decode_rec(ovl + tab + (u32)k * UNL_CODE_STRIDE, buf);
        if (strcmp(buf, k_codes[k]) == 0) nmatch++;
        else CHECK(0, "code %d: ROM \"%s\" != docs \"%s\"", k, buf, k_codes[k]);
    }
    CHECK(UNL_CODE_TABLE + 21u * UNL_CODE_STRIDE == UNL_CODE_MAINMENU, "record 21 address");
    /* oracle fixture bytes == ROM bytes */
    gc_rdram_clear();
    char p[1024];
    snprintf(p, sizeof p, "%s/base_carselect.gcfx.gz", fixdir);
    CHECK(load_gcfx_gz(p, 1, NULL) > 0, "load %s", p);
    CHECK(memcmp(gc_ptr(UNL_CODE_TABLE, 22 * UNL_CODE_STRIDE), ovl + tab, 22 * UNL_CODE_STRIDE) == 0,
          "fixture code table != ROM");
    CHECK(memcmp(gc_ptr(0x800F2A28u, 2728), mainc + (0x800F2A28u - GC_MAIN_VRAM), 2728) == 0,
          "fixture unl_recompute code != ROM");
    CHECK(memcmp(gc_ptr(0x8039C910u, 1844), ovl + (0x8039C910u - GC_OVL_VRAM), 1844) == 0,
          "fixture cheats_screen code != ROM");
    /* strings */
    CHECK(strings_in_order(str, nstr, k_cheat_names, 21) == 21, "cheat labels order");
    CHECK(strings_in_order(str, nstr, k_parts, 28) == 28, "part names order");
    CHECK(memcmp(mainc + (0x801211CCu - GC_MAIN_VRAM), "000F1CC5 EJK", 13) == 0, "backdoor name string");
    /* gear-ratio table: 8 rows x 6 floats (neutral, 1-4, reverse) */
    static const float g4[8][2] = { {1.29f, 1.0f}, {1.29f, 1.0f}, {1.30f, 1.02f}, {1.30f, 1.02f},
                                    {1.25f, 0.98f}, {1.25f, 0.98f}, {1.40f, 1.10f}, {1.40f, 1.10f} };
    for (int r = 0; r < 8; r++) {
        const u8 *row = mainc + (0x80110EC0u - GC_MAIN_VRAM) + (u32)r * 24u;
        u32 w3 = gc_be32(row + 12), w4 = gc_be32(row + 16), w1 = gc_be32(row + 4);
        float f3, f4, f1; memcpy(&f3, &w3, 4); memcpy(&f4, &w4, 4); memcpy(&f1, &w1, 4);
        CHECK(f1 == 3.1f && f3 == g4[r][0] && f4 == g4[r][1], "gear row %d = %g .. %g %g", r, f1, f3, f4);
    }
    printf("%s unlocks_rom: %d/22 code records match references/unlocks-and-cheats.md, labels/parts/backdoor/gear table from ROM\n",
           g_fail == f0 ? "PASS" : "FAIL", nmatch);
    free(mainc); free(ovl); free(str);
}

/* ---------------------------------------------------------- emulator -- */
#define NW 33
typedef struct { u32 frame; u32 w[NW]; } Line;
static Line *g_tr; static int g_ntr;
static int load_trace(const char *path)
{
    gzFile f = gzopen(path, "rb");
    if (!f) return -1;
    char buf[1024];
    int cap = 4096;
    g_tr = malloc(sizeof(Line) * (size_t)cap);
    while (gzgets(f, buf, sizeof buf)) {
        if (buf[0] != 'F') continue;
        Line L; char *s = buf + 2, *e;
        L.frame = (u32)strtoul(s, &e, 10);
        for (int i = 0; i < NW; i++) { s = e; L.w[i] = (u32)strtoul(s, &e, 16); }
        if (g_ntr == cap) { cap *= 2; g_tr = realloc(g_tr, sizeof(Line) * (size_t)cap); }
        g_tr[g_ntr++] = L;
    }
    gzclose(f);
    return g_ntr;
}
static int find_frame(u32 fr) { for (int i = 0; i < g_ntr; i++) if (g_tr[i].frame == fr) return i; return -1; }

/* trace columns (tools/unlocks/emu/m64ul.c W[]) */
enum { T_STATE = 0, T_A0 = 1, T_SEL = 3, T_EDGE = 4, T_HELD = 5, T_UPDN = 6, T_TIMER = 7, T_IDX = 8, T_CUR = 9,
       T_REV = 10, T_MIR = 15, T_COLL = 26, T_FOG = 27, T_INV = 28, T_MINES = 29, T_INIT = 31, T_EXIT = 32 };

static int g_calls;
static u32 rec_call(u32 fn, u32 a0, u32 a1, u32 a2, u32 a3)
{ (void)fn; (void)a0; (void)a1; (void)a2; (void)a3; g_calls++; return 0; }

static void feed(const Line *L)
{
    gc_w32(UNL_IN_EDGE, L->w[T_EDGE]);
    gc_w32(UNL_IN_HELD, L->w[T_HELD]);
    gc_w32(UNL_IN_UPDN, L->w[T_UPDN]);
    gc_w32(UNL_TIMER_SEC, L->w[T_TIMER]);
}
/* compare C state with the logged words; mask selects the bytes the C owns */
static int cmp_word(const Line *L, int col, u32 addr, u32 mask, const char *what)
{
    u32 c = gc_r32(addr) & mask, e = L->w[col] & mask;
    if (c == e) return 0;
    if (g_fail < 20) printf("  frame %u %s @0x%08X: C %08X emu %08X\n", L->frame, what, addr, c, e);
    g_fail++;
    return 1;
}
static int cmp_cheat_state(const Line *L)
{
    int bad = 0;
    bad += cmp_word(L, T_A0, 0x801164A0u, 0xFFFF0000u, "revealed[20]/menu-on");
    bad += cmp_word(L, T_SEL, UNL_CS_SEL, ~0u, "sel");
    bad += cmp_word(L, T_IDX, UNL_CODE_IDX, ~0u, "code idx");
    bad += cmp_word(L, T_CUR, UNL_CODE_CUR, ~0u, "code record");
    for (int k = 0; k < 5; k++) bad += cmp_word(L, T_REV + k, UNL_CHEAT_REVEALED + 4u * (u32)k, ~0u, "revealed");
    for (int k = 0; k < 11; k++)
        bad += cmp_word(L, T_MIR + k, UNL_CHEAT_VALUE + 4u * (u32)k, k == 10 ? 0xFFFF0000u : ~0u, "value mirror");
    bad += cmp_word(L, T_COLL, 0x8017A4D8u, 0xFF000000u, "car collisions");
    bad += cmp_word(L, T_FOG, 0x801427A0u, 0xFFFF0000u, "fog/super speed");
    bad += cmp_word(L, T_INV, 0x80142B00u, 0xFF000000u, "invincible");
    bad += cmp_word(L, T_MINES, 0x8013FECCu, 0xFFFF0000u, "mines");
    bad += cmp_word(L, T_INIT, UNL_CS_INIT, 0xFF000000u, "screen init");
    bad += cmp_word(L, T_EXIT, UNL_CS_EXIT, ~0u, "exit");
    return bad;
}
/* bytes the decompiled code can write, checked against a later dump */
static const struct { u32 a, n; } k_owned[] = {
    { 0x8011648Cu, 0x15 + 1 }, { 0x801164A4u, 42 },
    { 0x8017A4D8u, 1 }, { 0x8013FECCu, 2 }, { 0x801403D0u, 1 }, { 0x801427A0u, 2 }, { 0x80142B00u, 1 },
    { 0x80140418u, 1 }, { 0x8014061Au, 1 }, { 0x8013F2FCu, 1 }, { 0x80142DB0u, 1 }, { 0x80143F1Cu, 1 },
    { 0x8017A634u, 1 }, { 0x801407B0u, 1 }, { 0x801613ABu, 1 }, { 0x801407D0u, 1 },
    { UNL_CS_INIT, 1 }, { UNL_CS_SEL, 4 }, { UNL_CS_EXIT, 4 }, { UNL_CODE_CUR, 4 }, { UNL_CODE_IDX, 4 },
};
static int cmp_dump(const char *path, const char *tag)
{
    static u8 img[0x800000];
    memset(img, 0, sizeof img);
    if (load_gcfx_gz(path, 0, img) < 0) { printf("  cannot load %s\n", path); g_fail++; return 1; }
    int bad = 0;
    for (size_t i = 0; i < sizeof k_owned / sizeof k_owned[0]; i++)
        for (u32 k = 0; k < k_owned[i].n; k++) {
            u32 a = k_owned[i].a + k;
            if (gc_r8(a) != img[a & 0x7FFFFFu]) {
                if (bad < 8) printf("  %s 0x%08X: C %02X dump %02X\n", tag, a, gc_r8(a), img[a & 0x7FFFFFu]);
                bad++;
            }
        }
    g_fail += bad;
    return bad;
}

static void part_b(const char *dir)
{
    char p[1024];
    snprintf(p, sizeof p, "%s/emu_cheats.trace.gz", dir);
    if (load_trace(p) <= 0) { printf("FAIL unlocks_emu: cannot load %s\n", p); g_fail++; return; }
    unl_call = rec_call;

    /* B1: main menu, s01 (frame 1150) .. s02 (frame 1248) */
    int f0 = g_fail, frames = 0, on_frame = -1;
    gc_rdram_clear();
    snprintf(p, sizeof p, "%s/emu_s01_main_before.gcfx.gz", dir);
    load_gcfx_gz(p, 1, NULL);
    CHECK(gc_rs8(UNL_CHEAT_MENU_ON) == 0, "CHEATS item already on at s01");
    CHECK(gc_r32(UNL_CODE_CUR) == UNL_CODE_MAINMENU, "main menu armed with record 21");
    for (int i = find_frame(1150) + 1; i > 0 && i < g_ntr && g_tr[i].frame <= 1248; i++) {
        if (g_tr[i - 1].w[T_STATE] != 0x10u) continue;
        feed(&g_tr[i]);
        unl_main_menu_code_tail();
        frames++;
        if (on_frame < 0 && gc_rs8(UNL_CHEAT_MENU_ON)) on_frame = (int)g_tr[i].frame;
        cmp_word(&g_tr[i], T_A0, 0x801164A0u, 0x00FF0000u, "menu-on");
        cmp_word(&g_tr[i], T_IDX, UNL_CODE_IDX, ~0u, "code idx");
    }
    snprintf(p, sizeof p, "%s/emu_s02_main_after.gcfx.gz", dir);
    cmp_dump(p, "s02");
    printf("%s unlocks_emu main-menu CHEATS code: %d frames replayed, CHEATS item on at frame %d (emu RDRAM equal)\n",
           g_fail == f0 ? "PASS" : "FAIL", frames, on_frame);

    /* B2: CHEATS screen, s04 (frame 1438) .. exit */
    f0 = g_fail; frames = 0;
    int bad_frames = 0, exit_frame = -1;
    gc_rdram_clear();
    snprintf(p, sizeof p, "%s/emu_s04_cheats_enter.gcfx.gz", dir);
    load_gcfx_gz(p, 1, NULL);
    u32 cs_state = g_tr[find_frame(1438)].w[T_STATE];
    for (int i = find_frame(1438) + 1; i > 0 && i < g_ntr; i++) {
        if (g_tr[i - 1].w[T_STATE] != cs_state) break;
        feed(&g_tr[i]);
        if (g_tr[i].w[T_STATE] != cs_state && i + 1 < g_ntr) {
            /* transition frame: the screen it switches to clears the input
             * words before the harness samples them (logged edge = held = 0
             * on this line, held = B on the next). Reconstruct this frame's
             * inputs from the neighbours: newly held = edge. */
            u32 h = g_tr[i + 1].w[T_HELD];
            gc_w32(UNL_IN_EDGE, h & ~g_tr[i - 1].w[T_HELD]);
            gc_w32(UNL_IN_HELD, h);
        }
        unl_cheats_screen();
        frames++;
        if (cmp_cheat_state(&g_tr[i])) bad_frames++;
        if (gc_r32(UNL_CS_EXIT)) exit_frame = (int)g_tr[i].frame;
        if (g_tr[i].frame == 2466) {
            snprintf(p, sizeof p, "%s/emu_s05_cheats_after.gcfx.gz", dir);
            cmp_dump(p, "s05");
        }
    }
    snprintf(p, sizeof p, "%s/emu_s06_back_main.gcfx.gz", dir);
    cmp_dump(p, "s06");
    s32 rev = 0;
    for (u32 k = 0; k < 21; k++) rev += gc_rs8(UNL_CHEAT_REVEALED + k) != 0;
    printf("%s unlocks_emu CHEATS screen: %d frames replayed, %d mismatching, %d cheats revealed, exit at frame %d;"
           " ALL CARS=%d CAR COLLISIONS byte=%d INVINCIBLE=%d FOG=%d (emu RDRAM s05/s06 equal)\n",
           g_fail == f0 ? "PASS" : "FAIL", frames, bad_frames, rev, exit_frame,
           gc_rs16(UNL_CHEAT_ALLCARS), gc_rs8(0x8017A4D8u), gc_rs8(0x80142B00u), gc_rs8(0x801427A0u));
    CHECK(frames > 1000 && rev == 4, "replay coverage (frames %d, revealed %d)", frames, rev);
}

int main(int argc, char **argv)
{
    const char *dir = argc > 1 ? argv[1] : ".";
    gc_rdram_init();
    part_a(dir);
    part_b(dir);
    printf("%s unlocks_replay\n", g_fail ? "FAIL" : "PASS");
    return g_fail ? 1 : 0;
}

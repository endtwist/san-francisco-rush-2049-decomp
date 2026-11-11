/* gamecore/frontend/fe10_tracksetup.c — front-end overlay (image A): the
 * SELECT TRACK set-up 0x8038DFEC and its overlay callees, hand-ported 1:1 from
 * the ROM disassembly (tools/playable/mdis.py ADDR fn --dump
 * gamecore/frontend/fixtures/track.bin.gz), lane fe10 (docs/076). Every ROM
 * store and call is kept, in ROM order; every value is read from the mirror
 * (no ROM data compiled in; float constants built by lui are code). Registered
 * for image A (origin 'A') via fe10_tracksetup_entries[] (gamecore/ported/hand/
 * fe10_adapters.c); boot_overlay_install() routes it.
 *
 * Functions:
 *   0x8038DFEC fe_track_setup (void)        set-up, called by 0x8038E5DC while
 *                                           s8 0x803B7CD4 == 0
 *   0x8038B834 fe_track_venue_ok (venue)    venue accepted in this game mode
 *   0x8038ACB0 fe_track_row_ok (k)          option row k shown (ROM: k in a1,
 *                                           a0 is not read; callers' IPA map
 *                                           "8038ACB0=a1")
 *   0x8038C93C fe_track_screen_objects ()   the 48 screen-record objects + the
 *                                           fixed texts / matrices
 *   0x8038CD14 fe_track_venue_models ()     the carousel's venue models / track
 *                                           outline display lists
 *
 * Data (overlay .data/.bss, read from the mirror):
 *   0x803B6AF0  s32 string ids, indexed by screen-record +0
 *   0x803B6B14..0x803B7714  48 0x40-byte screen records (+0 kind, +4 object
 *               handle (-1 none), +0xC 0x24-byte matrix)
 *   0x803B7714 / 0x803B7718  s32 flags (= 1 by 0x8038C93C)
 *   0x803B77D4  s32 [mode][21] row shown defaults (0x54 bytes per game mode)
 *   0x803B7A20  f32 per venue (camera x)    0x803B7A6C sound-control record
 *   0x803B7CD0  sound handle                0x803B7CD4 s8 set up
 *   0x803B8314  s8 [venue] venue available
 *   0x803B8394  s32 (copied to the 0x8038C93C frame, its sp + 0x44)
 *   0x803B9264 / 74 / 7C / 80  text records (0x800B24EC)
 *   0x803B930C..0x803B9328  f32 scale / position constants
 *   0x803AF980  s32 (0: row 1 hidden)
 *   0x803BA220 / 0x803BA222  s16 angle (+ (s8 0x80142726 ? 5 x : 1), mod 0x800) / 0
 *   0x803BA84E  s16 venue shown             0x803BA852 s16 venue count (19)
 *   0x803BA856  s16 index of the venue among the accepted ones
 *   0x803BA85A  s16 cursor row              0x803BA878 s16 first visible row
 *   0x803BA898  s16 row count               0x803BA8B0 s16 row kind [row]
 *   0x803BA910  s8                           0x803BA918 0x18-byte venue carousel
 *               records [accepted index] (+0 s8 venue, +4/+0x10 f32 x, +8 f32
 *               -5.0, +0xC f32 0, +0x14 s8 slot relative to the selection)
 *   0x803BAC78  s32 (-1)   0x803BAC90 s32 venue (copy)   0x803BACCC f32 (0)
 *   0x803BAE10  f32 x3 camera (0, venue x - 5.0, 0)
 * Globals: 0x8014A110 s32 game mode, 0x8014A108 s16 players, 0x8014A118 +
 * 0x4C p player records (+0x48 profile), 0x8014978C s8 venue, 0x80146108 race
 * options (+0x15..+0x28), 0x8014611D the 20 option bytes, 0x80156994 s8
 * attract, 0x80154628 s8 / 0x801543D8 5-byte rows (CIRCUIT venue),
 * 0x80140BDC u8 language, 0x80142726 s8.
 *
 * fe10-mutate targets: tracksetup,tracksetup_venue_ok,tracksetup_row_ok,tracksetup_objects,tracksetup_models ; funcs: fe_track_venue_ok,fe_track_row_ok,fe_track_screen_objects,fe_track_setup,lang1,venue_ok,row_ok,arena_objects,copy16,glyph18,alloc,ribbon,fe_track_venue_models */
#include "ported/rt/pp_rt.h"
#include <string.h>
#include <math.h>

#define CI(addr, sig, lbl, n, ...) pp_call_i(addr, sig, lbl, n, ##__VA_ARGS__)
#define CV(addr, sig, lbl, n, ...) pp_call_v(addr, sig, lbl, n, ##__VA_ARGS__)
#define A pp_ai

#define MODE   0x8014A110u
#define NPL    0x8014A108u
#define REC0   0x8014A118u
#define VENUE  0x8014978Cu
#define ATTR   0x80156994u
#define OPT    0x80146108u
#define LANG   0x80140BDCu
#define SHOWN  0x803BA84Eu
#define VCNT   0x803BA852u
#define VIDX   0x803BA856u
#define CNT    0x803BA898u
#define KIND   0x803BA8B0u
#define CAR    0x803BA918u

static s32 lang1(void) { return (s32)(s8)(pp_ld_u8(LANG) - 1); }

/* 0x8038B834 (frame 0x18; uses s0 without saving it): 0 when the byte
 * 0x803B8314[venue] is 0 or 0x800F7644 (venue) says 0; else the venue is in
 * the game mode's range (address compares, unsigned): mode 4 14..17, mode 5
 * 18, mode 6 6..13, others 0..5. */
s32 fe_track_venue_ok(s32 venue)
{
    PP_FRAME_ROM(fp, 0x18); (void)fp;
    u32 s0 = (u32)venue + 0x803B8314u;
    if (pp_ld_s8(s0) == 0) return 0;
    if (CI(0x800F7644u, "i", "func_800F7644", 1, A((u32)venue)) == 0) return 0;
    s32 mode = pp_ld_s32(MODE);
    u32 lo, hi;
    if (mode == 4) { lo = 0x803B8322u; hi = 0x803B8326u; }
    else if (mode == 5) { lo = 0x803B8326u; hi = 0x803B8327u; }
    else if (mode == 6) { lo = 0x803B831Au; hi = 0x803B8322u; }
    else { lo = 0x803B8314u; hi = 0x803B831Au; }
    if (s0 < lo) return 0;
    return s0 < hi;
}

/* 0x8038ACB0 (leaf; reads only a1 = k): option row k shown. The default
 * 0x803B77D4 [mode * 0x54 + 4 k], then: mode 0 row 17: players < 3; mode 4
 * rows 5 / 6 / 7: option +0x20 == 1 / 0 / 2; mode 6 rows 9 / 11 / 10: option
 * +0x25 == 0 / 0 / 1; row 19 with 1 player: 0; row 12: 0 <= venue < 6; not
 * attract on venue 5: only row 0; word 0x803AF980 == 0: not row 1. */
s32 fe_track_row_ok(s32 k)
{
    s32 mode = pp_ld_s32(MODE);
    u32 v0 = (u32)k << 2;
    s32 v1 = pp_ld_s32(0x803B77D4u + (u32)mode * 0x54u + v0);
    if (mode == 0 && v0 == 0x44) v1 = pp_ld_s16(NPL) < 3;
    if (mode == 4) {
        if (v0 == 0x14) v1 = pp_ld_s8(OPT + 0x20) == 1;
        if (v0 == 0x18) v1 = pp_ld_s8(OPT + 0x20) == 0;
        if (v0 == 0x1C) v1 = pp_ld_s8(OPT + 0x20) == 2;
    }
    if (mode == 6) {
        if (v0 == 0x24) v1 = pp_ld_s8(OPT + 0x25) == 0;
        if (v0 == 0x2C) v1 = pp_ld_s8(OPT + 0x25) == 0;
        if (v0 == 0x28) v1 = pp_ld_s8(OPT + 0x25) == 1;
    }
    if (v0 == 0x4C && pp_ld_s16(NPL) == 1) v1 = 0;
    if (v0 == 0x30) {
        s32 v = pp_ld_s8(VENUE);
        v1 = v >= 0;
        if (v1) v1 = v < 6;
    }
    if (pp_ld_s8(ATTR) == 0 && pp_ld_s8(VENUE) == 5 && v0 != 0) v1 = 0;
    if (pp_ld_u32(0x803AF980u) == 0 && v0 == 4) v1 = 0;
    return v1;
}

static s32 venue_ok(s32 v) { return (s32)CI(0x8038B834u, "i", "fe_track_venue_ok", 1, A((u32)v)); }
static s32 row_ok(s32 k) { return (s32)CI(0x8038ACB0u, "i", "fe_track_row_ok", 1, A((u32)k)); }

/* 0x8038C93C (frame 0x48; clobbers s0..s7 / fp / f20..f26). The frame word
 * sp + 0x44 = the word 0x803B8394 (0x8008E06C's second argument); sp + 0x3E
 * is the text buffer of 0x800B24EC.
 * Each of the 48 screen records r without an object (+4 == -1): matrix r+0xC
 * = the identity 0x8011418C (memcpy 0x24), string 0x803B6AF0[r+0] ->
 * 0x80092E2C (id, 0, language - 1, 1) -> 0x8008E398 (str, r+0xC, -1, kind
 * 0..2 ? 0x42000 : 0) -> r+4; 0x8008E06C ((s16) handle, sp+0x44).
 * Then the texts 0x803B9264 / 74 / 7C / 80 (0x800B24EC (rec, sp+0x3E, 0,
 * language - 1, 1)) into the objects of records 42 / 43 / 44 / 46
 * (0x8008D870 ((s16) handle, text, -1)), and the matrices of records 42..47
 * (identity, 0x800B5898 (scale f32 0x803B930C, m), 0x8008B32C (m, m, 0.5),
 * 0x800B5940 (f32 0x803B9318, m)) with their positions; 0x803B7714 = 1,
 * 0x803B7718 = 1; 0x800B82C8 (). */
void fe_track_screen_objects(void)
{
    PP_FRAME_ROM(fp, 0x48);
    pp_st_u32(fp + 0x44, pp_ld_u32(0x803B8394u));
    for (u32 r = 0x803B6B14u; r != 0x803B7714u; r += 0x40) {
        if (pp_ld_s32(r + 4) != -1) continue;
        u32 m = r + 0xC;
        CI(0x80007C68u, "iii", "memcpy", 3, A(m), A(0x8011418Cu), A(0x24));
        u32 s = CI(0x80092E2Cu, "iiii", "string_copy_format", 4,
                   A(pp_ld_u32(0x803B6AF0u + 4u * pp_ld_u32(r))), A(0), A((u32)lang1()), A(1));
        u32 kind = pp_ld_u32(r);
        u32 fl = (kind == 0 || kind == 1 || kind == 2) ? 0x42000u : 0;
        /* 0x8008E398 returns the handle (registry 'v' is wrong for this use) */
        u32 h = CI(0x8008E398u, "iiii", "sign_extend_call", 4, A(s), A(m), A(0xFFFFFFFFu), A(fl));
        pp_st_u32(r + 4, h);
        CV(0x8008E06Cu, "ii", "func_8008E06C", 2, A((u32)(s32)(s16)h), A(fp + 0x44));
    }
    const u32 s0 = 0x803B6B14u;
    u32 t = CI(0x800B24ECu, "iiiii", "func_800B24EC", 5, A(0x803B9264u), A(fp + 0x3E), A(0), A((u32)lang1()), A(1));
    CV(0x8008D870u, "iii", "func_8008D870", 3, A((u32)(s32)pp_ld_s16(s0 + 0xA86)), A(t), A(0xFFFFFFFFu));
    CI(0x80007C68u, "iii", "memcpy", 3, A(0x803B75A0u), A(0x8011418Cu), A(0x24));
    f32 f22 = pp_ld_f32(0x803B930Cu);
    CV(0x800B5898u, "fi", "func_800B5898", 2, pp_af(f22), A(0x803B75A0u));
    pp_st_f32(s0 + 0xAB4, 115.0f);
    pp_st_f32(s0 + 0xAB0, 0.0f);
    pp_st_f32(s0 + 0xAB8, 200.0f);
    t = CI(0x800B24ECu, "iiiii", "func_800B24EC", 5, A(0x803B9274u), A(fp + 0x3E), A(0), A((u32)lang1()), A(1));
    CV(0x8008D870u, "iii", "func_8008D870", 3, A((u32)(s32)pp_ld_s16(s0 + 0xAC6)), A(t), A(0xFFFFFFFFu));
    t = CI(0x800B24ECu, "iiiii", "func_800B24EC", 5, A(0x803B927Cu), A(fp + 0x3E), A(0), A((u32)lang1()), A(1));
    CV(0x8008D870u, "iii", "func_8008D870", 3, A((u32)(s32)pp_ld_s16(s0 + 0xB06)), A(t), A(0xFFFFFFFFu));
    CI(0x80007C68u, "iii", "memcpy", 3, A(0x803B7620u), A(0x8011418Cu), A(0x24));
    CV(0x800B5898u, "fi", "func_800B5898", 2, pp_af(f22), A(0x803B7620u));
    f32 f20 = 100.0f, f24 = pp_ld_f32(0x803B9310u);
    pp_st_f32(s0 + 0xB38, f20);
    pp_st_f32(s0 + 0xB34, f24);
    pp_st_f32(s0 + 0xB30, pp_ld_f32(0x803B9314u));
    CV(0x8008B32Cu, "iif", "func_8008B32C", 3, A(0x803B7620u), A(0x803B7620u), pp_af(0.5f));
    CI(0x80007C68u, "iii", "memcpy", 3, A(0x803B7660u), A(0x8011418Cu), A(0x24));
    CV(0x800B5898u, "fi", "func_800B5898", 2, pp_af(f22), A(0x803B7660u));
    CV(0x800B5940u, "fi", "func_800B5940", 2, pp_af(pp_ld_f32(0x803B9318u)), A(0x803B7660u));
    pp_st_f32(s0 + 0xB74, f24);
    pp_st_f32(s0 + 0xB78, f20);
    pp_st_f32(s0 + 0xB70, pp_ld_f32(0x803B931Cu));
    t = CI(0x800B24ECu, "iiiii", "func_800B24EC", 5, A(0x803B9280u), A(fp + 0x3E), A(0), A((u32)lang1()), A(1));
    CV(0x8008D870u, "iii", "func_8008D870", 3, A((u32)(s32)pp_ld_s16(s0 + 0xB86)), A(t), A(0xFFFFFFFFu));
    CI(0x80007C68u, "iii", "memcpy", 3, A(0x803B76A0u), A(0x8011418Cu), A(0x24));
    CV(0x800B5898u, "fi", "func_800B5898", 2, pp_af(f22), A(0x803B76A0u));
    f24 = pp_ld_f32(0x803B9320u);
    pp_st_f32(s0 + 0xBB8, f20);
    pp_st_f32(s0 + 0xBB4, f24);
    pp_st_f32(s0 + 0xBB0, pp_ld_f32(0x803B9324u));
    CV(0x8008B32Cu, "iif", "func_8008B32C", 3, A(0x803B76A0u), A(0x803B76A0u), pp_af(0.5f));
    CI(0x80007C68u, "iii", "memcpy", 3, A(0x803B76E0u), A(0x8011418Cu), A(0x24));
    CV(0x800B5898u, "fi", "func_800B5898", 2, pp_af(f22), A(0x803B76E0u));
    pp_st_f32(s0 + 0xBF4, f24);
    pp_st_f32(s0 + 0xBF8, f20);
    pp_st_f32(s0 + 0xBF0, pp_ld_f32(0x803B9328u));
    pp_st_u32(0x803B7714u, 1);
    pp_st_u32(0x803B7718u, 1);
    CV(0x800B82C8u, "", "particle_velocity_set", 0);
}

/* the arena objects of 0x8038CD14 (game modes 4 / 6): venues first .. lim - 1
 * (s8 0x8014978C is the loop counter), each unlocked one (0x800F7644 (v))
 * without an object (record 0x803B7CE4 + 0x48 v, +0 == -1): string
 * 0x803B7738[v] -> 0x80092E2C (id, 0, language - 1, 1) -> 0x8008E398 (str,
 * rec+0x18, -1, 0) -> rec+0; matrix rec+0x18: 0x8008B32C (identity
 * 0x8011418C, m, sc), 0x800B5898 (f, m); rec+0x3C..0x44 = the f32 x3 at pos.
 * The venue byte is restored from the frame word fp + save at the end. */
static void arena_objects(u32 fp, u32 save, s32 first, s32 lim, f32 f_b5898, f32 sc, u32 pos)
{
    s32 saved = pp_ld_s8(VENUE);
    pp_st_u8(VENUE, (u8)first);
    s32 s5 = pp_ld_s8(VENUE);
    pp_st_u32(fp + save, (u32)saved);
    if (s5 < lim) {
        do {
            u32 ok = CI(0x800F7644u, "i", "func_800F7644", 1, A((u32)s5));
            s5 = pp_ld_s8(VENUE);
            if (ok != 0 && pp_ld_s32(0x803B7CE4u + (u32)s5 * 0x48u) == -1) {
                u32 s = CI(0x80092E2Cu, "iiii", "string_copy_format", 4,
                           A(pp_ld_u32(0x803B7738u + ((u32)s5 << 2))), A(0), A((u32)lang1()), A(1));
                u32 h = CI(0x8008E398u, "iiii", "sign_extend_call", 4, A(s), A(0x803B7CE4u + (u32)pp_ld_s8(VENUE) * 0x48u + 0x18),
                           A(0xFFFFFFFFu), A(0));
                u32 r = 0x803B7CE4u + (u32)pp_ld_s8(VENUE) * 0x48u;
                pp_st_u32(r, h);
                CV(0x8008B32Cu, "iif", "func_8008B32C", 3, A(0x8011418Cu), A(r + 0x18), pp_af(sc));
                CV(0x800B5898u, "fi", "func_800B5898", 2, pp_af(f_b5898), A(0x803B7CE4u + (u32)pp_ld_s8(VENUE) * 0x48u + 0x18));
                s5 = pp_ld_s8(VENUE);
                r = 0x803B7CE4u + (u32)s5 * 0x48u;
                pp_st_f32(r + 0x3C, pp_ld_f32(pos));
                pp_st_f32(r + 0x40, pp_ld_f32(pos + 4));
                pp_st_f32(r + 0x44, pp_ld_f32(pos + 8));
            }
            pp_st_u8(VENUE, (u8)(s5 + 1));
            s5 = pp_ld_s8(VENUE);
        } while (s5 < lim);
    }
    pp_st_u8(VENUE, (u8)pp_ld_u32(fp + save));
}

/* the 16 bytes at src -> dst (lw / sw pairs in ROM order) */
static void copy16(u32 dst, u32 src)
{
    pp_st_u32(dst, pp_ld_u32(src));
    pp_st_u32(dst + 4, pp_ld_u32(src + 4));
    pp_st_u32(dst + 8, pp_ld_u32(src + 8));
    pp_st_u32(dst + 12, pp_ld_u32(src + 12));
}

/* a string's 0x58-byte glyph record +0x18 (table 0x801161F4 [v >> 10] + (v & 0x3FF) x 0x58) */
static u32 glyph18(u32 v)
{
    return pp_ld_u32(0x801161F4u + ((u32)((s32)v >> 10) << 3)) + (v & 0x3FFu) * 0x58u + 0x18u;
}

static u32 alloc(u32 size) { return CI(0x80097470u, "ii", "audio_dma_sync", 2, A(0), A(size)); }

/* the ribbon of one venue's track outline (display list at s3, vertices at
 * *s0; t5 = the path 0x801407F0: +0 u16 point count, +4 s16 x3 points). */
static u32 ribbon(u32 fp, u32 *s0p, u32 s3, f32 f26, f32 f28)
{
    const u32 t5 = 0x801407F0u;
    u32 s0 = *s0p;
    s32 n = pp_ld_s32(0x803B7CD8u);
    if (n <= 0) return s3;
    s32 t2 = 0, s4 = 0, t1;
    pp_st_f32(fp + 0x150, f26);
    pp_st_f32(fp + 0x14C, f28);
    do {
        f26 = pp_ld_f32(fp + 0x150);
        f28 = pp_ld_f32(fp + 0x14C);
        s32 s1 = 0, s5, s6, t0, a3, a0, t8;
        u32 v0;
        if (s4 > 0) { v0 = pp_ld_u16(t5); s5 = (s32)(v0 * (u32)(s4 - 1)) / n; }
        else { s5 = -1; v0 = pp_ld_u16(t5); }
        a0 = n - 1;
        t1 = s4 + 1;
        s6 = (s32)(v0 * (u32)s4) / n;
        if (s4 < a0) {
            t0 = (s32)(v0 * (u32)t1) / n;
            t8 = n - 2;
        } else {
            pp_st_u32(fp + 0x3C, (u32)t2);
            t0 = (s32)CI(0x800BA61Cu, "i", "func_800BA61C", 1, A((u32)(s32)pp_ld_s16(0x80151CEAu)));
            n = pp_ld_s32(0x803B7CD8u);
            t1 = s4 + 1;
            a0 = n - 1;
            t8 = n - 2;
        }
        if (s4 < t8) a3 = (s32)((u32)pp_ld_u16(t5) * (u32)(s4 + 2)) / n;
        else a3 = -1;
        u32 v1 = pp_ld_u32(t5 + 4);
        u32 a1 = v1 + (u32)s6 * 6u;
        f32 f4 = (f32)pp_ld_s16(a1), f10 = (f32)pp_ld_s16(a1 + 4);
        u32 a2 = v1 + (u32)t0 * 6u;
        s32 t8v = pp_ld_s16(a2), t7v = pp_ld_s16(a2 + 4);
        pp_st_f32(fp + 0x14C, f28);
        f32 f16 = f4 + f26;
        pp_st_f32(fp + 0x150, f26);
        f32 f22 = f10 + f28;
        f32 f18 = (f32)t8v + f26;
        f32 f24 = (f32)t7v + f28;
        f32 f12, f20, f6, f8, f2, f30, f0, f14;
        if (s5 != -1) {
            u32 p = v1 + (u32)s5 * 6u;
            f12 = f24 - f22;
            pp_st_f32(fp + 0x198, (f32)pp_ld_s16(p) + pp_ld_f32(fp + 0x150));
            pp_st_f32(fp + 0x194, (f32)pp_ld_s16(p + 4) + pp_ld_f32(fp + 0x14C));
        } else {
            f8 = f18 - f16;
            f12 = f24 - f22;
            pp_st_f32(fp + 0x198, f16 - f8);
            pp_st_f32(fp + 0x194, f22 - f12);
        }
        if (a3 != -1) {
            u32 p = v1 + (u32)a3 * 6u;
            f32 x = (f32)pp_ld_s16(p), z = (f32)pp_ld_s16(p + 4);
            f20 = x + pp_ld_f32(fp + 0x150);
            pp_st_f32(fp + 0x17C, z + pp_ld_f32(fp + 0x14C));
        } else {
            f6 = f18 - f16;
            f10 = f12 + f24;
            f20 = f6 + f18;
            pp_st_f32(fp + 0x17C, f10);
        }
        /* the corner offsets: half the sum of the unit normals x 100 */
        f8 = pp_ld_f32(fp + 0x198);
        f4 = pp_ld_f32(fp + 0x194);
        f28 = f16 - f18;
        s32 t6h = pp_ld_s16(0x801407D6u);
        s32 nv = 4;
        f26 = f8 - f16;
        f2 = f22 - f4;
        f6 = f26 * f26;
        f30 = f18 - f20;
        f10 = f2 * f2;
        f0 = f6 + f10;
        f8 = f28 * f28;
        f6 = pp_ld_f32(fp + 0x17C);
        f4 = f12 * f12;
        f14 = f6 - f24;
        f10 = f30 * f30;
        pp_st_f32(fp + 0x50, f14);
        f0 = sqrtf(f0);
        pp_st_f32(fp + 0x170, f0);
        f0 = f8 + f4;
        f8 = f14 * f14;
        f6 = f12 * 100.0f;
        f0 = sqrtf(f0);
        pp_st_f32(fp + 0x164, f0);
        f0 = f10 + f8;
        f10 = pp_ld_f32(fp + 0x164);
        f8 = f6 / f10;
        pp_st_f32(fp + 0x20, f10);
        f6 = f2 * 100.0f;
        f4 = pp_ld_f32(fp + 0x170);
        pp_st_f32(fp + 0x24, f4);
        f6 = f6 / f4;
        pp_st_f32(fp + 0x4C, f8);
        pp_st_f32(fp + 0x28, f8);
        f4 = f28 * 100.0f;
        f0 = sqrtf(f0);
        f6 = f6 + f8;
        f8 = pp_ld_f32(fp + 0x20);
        f6 = f6 / 2.0f;
        f4 = f4 / f8;
        pp_st_f32(fp + 0x48, f6);
        pp_st_f32(fp + 0x20, f6);
        f8 = f26 * 100.0f;
        f10 = f6 + f16;
        f6 = pp_ld_f32(fp + 0x24);
        pp_st_f32(fp + 0x44, f10);
        pp_st_f32(fp + 0xB0, f10);
        f8 = f8 / f6;
        pp_st_f32(fp + 0x5C, f4);
        f6 = f8 + f4;
        f2 = f6 / 2.0f;
        f6 = f2 + f22;
        f14 = f22 - f2;
        pp_st_f32(fp + 0x38, f6);
        pp_st_f32(fp + 0xB8, pp_ld_f32(fp + 0x38));
        f8 = (f32)pp_ld_s16(a1 + 2);
        pp_st_f32(fp + 0xC4, f14);
        f8 = f8 + pp_ld_f32(fp + 0x148);
        f8 = f8 + 50.0f;
        f6 = pp_ld_f32(fp + 0x20);
        f12 = f16 - f6;
        pp_st_f32(fp + 0xB4, f8);
        pp_st_f32(fp + 0xBC, f12);
        s32 t7b = pp_ld_s16(a1 + 2);
        pp_st_f32(fp + 0xD4, f10);
        f10 = pp_ld_f32(fp + 0x50);
        pp_st_f32(fp + 0xC8, f12);
        pp_st_f32(fp + 0xD0, f14);
        f6 = (f32)t7b;
        f6 = f6 + pp_ld_f32(fp + 0x148);
        f6 = f6 + 50.0f;
        pp_st_f32(fp + 0xC0, f6);
        f6 = (f32)t6h;
        f6 = f6 + pp_ld_f32(fp + 0x148);
        f20 = f6 - 50.0f;
        f6 = pp_ld_f32(fp + 0x38);
        f8 = pp_ld_f32(fp + 0x28);
        pp_st_f32(fp + 0xDC, f6);
        pp_st_f32(fp + 0xCC, f20);
        pp_st_f32(fp + 0xD8, f20);
        f10 = f10 * 100.0f;
        f6 = f10 / f0;
        f10 = f8 + f6;
        f6 = f30 * 100.0f;
        f2 = f10 / 2.0f;
        f10 = f6 / f0;
        f22 = f2 + f18;
        f14 = f18 - f2;
        pp_st_f32(fp + 0xE0, f22);
        f8 = f4 + f10;
        f10 = pp_ld_f32(fp + 0x148);
        f12 = f8 / 2.0f;
        f26 = f12 + f24;
        f16 = f24 - f12;
        pp_st_f32(fp + 0xE8, f26);
        s32 t9b = pp_ld_s16(a2 + 2);
        pp_st_f32(fp + 0xEC, f14);
        pp_st_f32(fp + 0xF4, f16);
        f4 = (f32)t9b;
        f8 = f4 + f10;
        f4 = f8 + 50.0f;
        f6 = pp_ld_f32(fp + 0x148);
        pp_st_f32(fp + 0xE4, f4);
        s32 t8c = pp_ld_s16(a2 + 2);
        pp_st_f32(fp + 0xF8, f14);
        pp_st_f32(fp + 0x100, f16);
        pp_st_f32(fp + 0xFC, f20);
        pp_st_f32(fp + 0x104, f22);
        f8 = (f32)t8c;
        pp_st_f32(fp + 0x10C, f26);
        pp_st_f32(fp + 0x108, f20);
        f4 = f8 + f6;
        f6 = pp_ld_f32(fp + 0xB4);
        f8 = f4 + 50.0f;
        pp_st_f32(fp + 0xF0, f8);
        if (s4 == a0) {
            /* the last segment: the first four corners raised by f32 0x803B9340 */
            f24 = pp_ld_f32(0x803B9340u);
            f10 = pp_ld_f32(fp + 0xC0);
            f4 = f6 + f24;
            f6 = pp_ld_f32(fp + 0xCC);
            f8 = f10 + f24;
            f10 = pp_ld_f32(fp + 0xD8);
            pp_st_f32(fp + 0xB4, f4);
            f4 = f6 + f24;
            pp_st_f32(fp + 0xC0, f8);
            f8 = f10 + f24;
            pp_st_f32(fp + 0xCC, f4);
            pp_st_f32(fp + 0xD8, f8);
        }
        f22 = pp_ld_f32(0x803B9344u);
        for (u32 o = 0xB0; o != 0x110; o += 4)
            pp_st_f32(fp + o, pp_ld_f32(fp + o) * f22);
        if (s4 == a0) nv = 8;
        /* the vertices (s16 x16, flag 0x8000, colour 0x803B8354) */
        if (nv > 0) {
            u32 v = fp + 0xB0 + (u32)s1 * 12u;
            do {
                f32 x = pp_ld_f32(v);
                s1++;
                v += 12;
                nv = 4;
                s0 += 16;
                pp_st_s16(s0 - 0x10, pp_f2i_s16(x * 16.0f));
                pp_st_s16(s0 - 0xE, pp_f2i_s16(pp_ld_f32(v - 8) * 16.0f));
                f32 z = pp_ld_f32(v - 4);
                pp_st_u16(s0 - 0xA, 0x8000);
                pp_st_u16(s0 - 8, 0);
                pp_st_u16(s0 - 6, 0);
                pp_st_s16(s0 - 0xC, pp_f2i_s16(z * 16.0f));
                pp_st_u8(s0 - 4, pp_ld_u8(0x803B8354u));
                pp_st_u8(s0 - 3, pp_ld_u8(0x803B8355u));
                pp_st_u8(s0 - 2, pp_ld_u8(0x803B8356u));
                pp_st_u8(s0 - 1, pp_ld_u8(0x803B8357u));
                a0 = pp_ld_s32(0x803B7CD8u) - 1;
                if (s4 == a0) nv = 8;
            } while (s1 < nv);
        }
        /* G_VTX (the venue's unaligned vertex block + 16 t2), 4 G_TRI2 */
        if (s4 == a0) {
            u32 d = s3;
            pp_st_u32(d, 0x01004008u);
            s32 ven = pp_ld_s8(VENUE);
            s3 += 8;
            u32 e = s3;
            pp_st_u32(d + 4, pp_ld_u32(0x803BABE8u + ((u32)ven << 2)) + ((u32)t2 << 4));
            pp_st_u32(e, 0x01004010u);
            ven = pp_ld_s8(VENUE);
            s3 += 8;
            pp_st_u32(e + 4, pp_ld_u32(0x803BABE8u + ((u32)ven << 2)));
        } else {
            u32 d = s3;
            pp_st_u32(d, 0x01008010u);
            s32 ven = pp_ld_s8(VENUE);
            s3 += 8;
            pp_st_u32(d + 4, pp_ld_u32(0x803BABE8u + ((u32)ven << 2)) + ((u32)t2 << 4));
        }
        {
            u32 d = s3;
            s3 += 8;
            pp_st_u32(d, 0x06000802u);
            pp_st_u32(d + 4, 0x000A0208u);
            d = s3;
            s3 += 8;
            pp_st_u32(d, 0x06020A04u);
            pp_st_u32(d + 4, 0x000C040Au);
            d = s3;
            s3 += 8;
            pp_st_u32(d + 4, 0x000E060Cu);
            pp_st_u32(d, 0x06040C06u);
            d = s3;
            pp_st_u32(d + 4, 0x0008000Eu);
            pp_st_u32(d, 0x06060E00u);
        }
        n = pp_ld_s32(0x803B7CD8u);
        s4 = t1;
        t2 += 4;
        s3 += 8;
    } while (t1 < n);
    *s0p = s0;
    return s3;
}

/* 0x8038CD14 (frame 0x1E8; saves only ra). The venue models of the SELECT
 * TRACK carousel; s8 0x8014978C is the loop counter (restored at the end).
 *   mode 4: arenas 14..17 (0x803B932C scale, 1.0, positions 0x803B8370);
 *   mode 6: arenas 6..13 (0x803B9330, 1.0, 0x803B837C); mode 5: nothing;
 *   else the tracks 0..5, each unlocked one (0x800F7644 (v)): its resource
 *   0x9E + v (0x80097798 (id, 0, 0, 0, 0) -> 0x803B7CDC, 0x80096298 (h) ->
 *   0x80153F20, 0x800BADE0 (), 0x800BAAA0 (): the path 0x801407F0); centre
 *   (-(min + max) / 2 of the s16 bounds 0x801407B4 / 0x801407D4) and scale
 *   f32 0x803B933C / the larger x / z extent -> rec+0x14; the name's glyph
 *   record +0x18 saved to 0x803BAB58 + 16 v; two blocks 0x80097470 (0,
 *   n 0x40 + 0x47 / n 0x28 + 0x3F) (n = s32 0x803B7CD8 segments) ->
 *   0x803BABE8 / 0x803BABC8 [v], aligned -> 0x803BAAF4 / 0x803BAAF0 + 16 v;
 *   the display list: a 0x20-byte header, per segment a ribbon quad (4 / 8
 *   vertices, G_VTX + 4 G_TRI2), 0xD7000002 / -1, 0xDF000000; record
 *   0x803BAAE8 + 16 v (+0 / +2 = 0, +4 = 0.0) -> the glyph record; the
 *   venue object (string -> 0x8008E398, 0x8008B32C, 0x800B5898 (f32
 *   0x803B934C), position 0x803B8358) when it has none; the resource
 *   released (0x80096130) and 0x803B7CDC = -1. Then the heading 0x803B7784:
 *   its glyph record +0x18 saved to 0x803BABB8 and replaced by row 6
 *   (0x803BAB48; two empty blocks 0x803BAC00 / 0x803BABE0, aligned
 *   0x803BAB54 / 0x803BAB50), venue record 19's object (f32 0x803B9350,
 *   position 0x803B8364) when it has none.
 *   Every mode: 0x803BAAE0 = 1, f32 0x803B7CE0 = 0. */
void fe_track_venue_models(void)
{
    PP_FRAME_ROM(fp, 0x1E8);
    s32 mode = pp_ld_s32(MODE);
    if (mode == 4) {
        arena_objects(fp, 0x1DC, 14, 0x12, pp_ld_f32(0x803B932Cu), 1.0f, 0x803B8370u);
        goto done;
    }
    if (mode == 6) {
        arena_objects(fp, 0x1CC, 6, 0xE, pp_ld_f32(0x803B9330u), 1.0f, 0x803B837Cu);
        goto done;
    }
    if (mode == 5) goto done;
    {
        s32 saved = pp_ld_s8(VENUE);
        pp_st_u8(VENUE, 0);
        s32 s5 = pp_ld_s8(VENUE);
        pp_st_u32(fp + 0x1B4, (u32)saved);
        if (s5 < 6) {
            do {
                u32 ok = CI(0x800F7644u, "i", "func_800F7644", 1, A((u32)s5));
                s5 = pp_ld_s8(VENUE);
                if (ok == 0) goto next;
                if (s5 >= 0 && s5 < 6) {
                    pp_st_u32(fp + 0x10, 0);
                    u32 h = CI(0x80097798u, "iiiii", "func_80097798", 5, A((u32)s5 + 0x9E), A(0), A(0), A(0), A(0));
                    pp_st_u32(0x803B7CDCu, h);
                    pp_st_u32(0x80153F20u, CI(0x80096298u, "i", "slot_value_get", 1, A(h)));
                    CV(0x800BADE0u, "", "audio_dsp_process", 0);
                    CV(0x800BAAA0u, "", "audio_effect_apply", 0);
                    s5 = pp_ld_s8(VENUE);
                } else pp_st_u32(0x803B7CDCu, 0xFFFFFFFFu);
                /* centre and scale of the path */
                s32 v0 = pp_ld_s16(0x801407B4u), v1 = pp_ld_s16(0x801407D4u);
                s32 a0 = pp_ld_s16(0x801407B8u), a1 = pp_ld_s16(0x801407D8u);
                f32 f26 = (f32)(-(v0 + v1) / 2);
                s32 t8 = -(a0 + a1);
                s32 y0 = pp_ld_s16(0x801407B6u), y1 = pp_ld_s16(0x801407D6u);
                s32 t1 = v0 - v1, t0 = a0 - a1;
                f32 f28 = (f32)(t8 / 2);
                pp_st_f32(fp + 0x148, (f32)(-(y0 + y1) / 2));
                s32 ext = t0 < t1 ? t1 : t0;
                pp_st_f32(0x803B7CF8u + (u32)s5 * 0x48u, pp_ld_f32(0x803B933Cu) / (f32)ext);
                u32 str = CI(0x80092E2Cu, "iiii", "string_copy_format", 4, A(pp_ld_u32(0x803B7738u + ((u32)s5 << 2))), A(0), A((u32)lang1()), A(1));
                u32 g = glyph18(str);
                pp_st_u32(fp + 0x13C, str);
                copy16(0x803BAB58u + ((u32)pp_ld_s8(VENUE) << 4), g);
                u32 sz = ((u32)pp_ld_s32(0x803B7CD8u) << 6) + 0x40;
                pp_st_u32(fp + 0x6C, g);
                pp_st_u32(fp + 0x12C, sz);
                u32 vb = alloc(sz + 7);
                s5 = pp_ld_s8(VENUE);
                u32 s0 = (vb + 7) & ~7u;
                pp_st_u32(0x803BABE8u + ((u32)s5 << 2), vb);
                pp_st_u32(0x803BAAF4u + ((u32)s5 << 4), s0);
                sz = (u32)pp_ld_s32(0x803B7CD8u) * 40u + 0x38;
                pp_st_u32(fp + 0x128, sz);
                u32 db = alloc(sz + 7);
                s5 = pp_ld_s8(VENUE);
                pp_st_u32(0x803BABC8u + ((u32)s5 << 2), db);
                u32 dl = (db + 7) & ~7u;
                pp_st_u32(0x803BAAF0u + ((u32)s5 << 4), dl);
                pp_st_u32(dl, 0xD7000000u);
                pp_st_u32(dl + 4, 0xFFFFFFFFu);
                pp_st_u32(dl + 8, 0xE7000000u);
                pp_st_u32(dl + 0xC, 0);
                pp_st_u32(dl + 0x14, 0xC8112230u);
                pp_st_u32(dl + 0x10, 0xE200001Cu);
                pp_st_u32(dl + 0x1C, 0xFFFE7C38u);
                pp_st_u32(dl + 0x18, 0xFCFFFFFFu);
                u32 s3 = ribbon(fp, &s0, dl + 0x20, f26, f28);
                pp_st_u32(s3 + 4, 0xFFFFFFFFu);
                pp_st_u32(s3, 0xD7000002u);
                pp_st_u32(s3 + 8, 0xDF000000u);
                pp_st_u32(s3 + 12, 0);
                {
                    u32 r = 0x803BAAE8u + ((u32)pp_ld_s8(VENUE) << 4);
                    pp_st_u16(r + 2, 0);
                    pp_st_u16(r, 0);
                    u32 w0 = pp_ld_u32(r);
                    u32 d = pp_ld_u32(fp + 0x6C);
                    pp_st_f32(r + 4, 0.0f);
                    pp_st_u32(d, w0);
                    pp_st_u32(d + 4, pp_ld_u32(r + 4));
                    pp_st_u32(d + 8, pp_ld_u32(r + 8));
                    pp_st_u32(d + 12, pp_ld_u32(r + 12));
                }
                s5 = pp_ld_s8(VENUE);
                if (pp_ld_s32(0x803B7CE4u + (u32)s5 * 0x48u) == -1) {
                    u32 h = CI(0x8008E398u, "iiii", "sign_extend_call", 4, A(pp_ld_u32(fp + 0x13C)),
                               A(0x803B7CE4u + (u32)s5 * 0x48u + 0x18), A(0xFFFFFFFFu), A(0));
                    u32 r = 0x803B7CE4u + (u32)pp_ld_s8(VENUE) * 0x48u;
                    pp_st_u32(r, h);
                    CV(0x8008B32Cu, "iif", "func_8008B32C", 3, A(0x8011418Cu), A(r + 0x18), pp_af(1.0f));
                    CV(0x800B5898u, "fi", "func_800B5898", 2, pp_af(pp_ld_f32(0x803B934Cu)), A(0x803B7CE4u + (u32)pp_ld_s8(VENUE) * 0x48u + 0x18));
                    s5 = pp_ld_s8(VENUE);
                    r = 0x803B7CE4u + (u32)s5 * 0x48u;
                    pp_st_f32(r + 0x3C, pp_ld_f32(0x803B8358u));
                    pp_st_f32(r + 0x40, pp_ld_f32(0x803B835Cu));
                    pp_st_f32(r + 0x44, pp_ld_f32(0x803B8360u));
                }
                if (pp_ld_s32(0x803B7CDCu) != -1) {
                    CV(0x80096130u, "i", "func_80096130", 1, A(pp_ld_u32(0x803B7CDCu)));
                    s5 = pp_ld_s8(VENUE);
                }
                pp_st_u32(0x803B7CDCu, 0xFFFFFFFFu);
            next:
                pp_st_u8(VENUE, (u8)(s5 + 1));
                s5 = pp_ld_s8(VENUE);
            } while (s5 < 6);
        }
        pp_st_u8(VENUE, (u8)pp_ld_u32(fp + 0x1B4));
        /* the heading (row 6) */
        u32 str = CI(0x80092E2Cu, "iiii", "string_copy_format", 4, A(pp_ld_u32(0x803B7784u)), A(0), A((u32)lang1()), A(1));
        u32 g = glyph18(str);
        copy16(0x803BABB8u, g);
        u32 b = alloc(((u32)pp_ld_s32(0x803B7CD8u) << 6) + 0x47);
        u32 n5 = (u32)pp_ld_s32(0x803B7CD8u) * 5u;
        pp_st_u32(0x803BAC00u, b);
        pp_st_u32(0x803BAB54u, (b + 7) & ~7u);
        b = alloc(n5 * 8u + 0x3F);
        pp_st_u32(0x803BABE0u, b);
        pp_st_u32(0x803BAB50u, (b + 7) & ~7u);
        pp_st_u16(0x803BAB4Au, 0);
        pp_st_u16(0x803BAB48u, 0);
        pp_st_f32(0x803BAB4Cu, 0.0f);
        copy16(g, 0x803BAB48u);
        if (pp_ld_s32(0x803B823Cu) == -1) {
            u32 h = CI(0x8008E398u, "iiii", "sign_extend_call", 4, A(str), A(0x803B8254u), A(0xFFFFFFFFu), A(0));
            pp_st_u32(0x803B823Cu, h);
            CV(0x8008B32Cu, "iif", "func_8008B32C", 3, A(0x8011418Cu), A(0x803B8254u), pp_af(1.0f));
            CV(0x800B5898u, "fi", "func_800B5898", 2, pp_af(pp_ld_f32(0x803B9350u)), A(0x803B8254u));
            pp_st_f32(0x803B8278u, pp_ld_f32(0x803B8364u));
            pp_st_f32(0x803B827Cu, pp_ld_f32(0x803B8368u));
            pp_st_f32(0x803B8280u, pp_ld_f32(0x803B836Cu));
        }
    }
done:
    pp_st_u8(0x803BAAE0u, 1);
    pp_st_f32(0x803B7CE0u, 0.0f);
}

/* 0x8038DFEC (frame 0x18; saves only ra: s0..s7 / fp / f20..f26 clobbered).
 * Cursor 0x803BA85A, first row 0x803BA878, 0x803BA910 = 0, 0x803BAC78 = -1;
 * the row list: count 0x803BA898 = 0, every k 0..20 that 0x8038ACB0 (k)
 * accepts appended to the row kinds 0x803BA8B0. 0x8038CD14 (the venue
 * models). The venue (s8 0x8014978C, s16 shown 0x803BA84E): CIRCUIT (mode
 * 3): byte 0x801543D8 [5 x s8 0x80154628], nothing else; else 0x800CDC3C
 * (profile 1, mode) + 14 (mode 4) / 18 (mode 5) / 6 (mode 6) / 0; if
 * 0x8038B834 rejects it: 14 / 18 / 6 / 0; every player's profile records it
 * (0x800CDAE0 (profile, mode, venue - base)); the 20 option bytes
 * 0x8014611D.. from profile 1 (0x800B4B94 (profile, 0x15 + i)).
 * 0x800C9BE0 (), 0x800B8374 (), 0x8038C93C (); 0x803B7CD0 = 0x800B37E8 (0, 0,
 * 0x803B7A6C, 0x11). 0x803BA856 = the venue's index among the accepted
 * venues 0..18 (left as is when it is not one). The carousel: count
 * 0x803BA852 = 19, per accepted venue v (index i, selection n = 0x803BA856):
 * rec 0x803BA918 + 0x18 i: +0x14 = i - n (+ count if < 0), +0 = v, +0x10 =
 * 0 (i == n) / x + 100 n (n < count / 2) / x - 100 (count - n), +8 = -5.0,
 * +0xC = 0, +4 = +0x10; x starts at 0, steps -100, wraps by + 100 count
 * below -(100 count / 2). Camera 0x803BAE10 = (0, f32 0x803B7A20 [venue of
 * the selection] - 5.0, 0); 0x8038A634 (1); angle s16 0x803BA220 += (s8
 * 0x80142726 ? 5 x : 1) mod 0x800, 0x803BA222 = 0; 0x800B821C (1),
 * 0x800B811C (), 0x800B6138 (); 0x803B7CD4 = 1, 0x803BAC78 = -1, 0x803BAC90 =
 * venue, f32 0x803BACCC = 0. */
void fe_track_setup(void)
{
    PP_FRAME_ROM(fp, 0x18); (void)fp;
    pp_st_s16(0x803BA85Au, 0);
    pp_st_s16(0x803BA878u, 0);
    pp_st_u8(0x803BA910u, 0);
    pp_st_u32(0x803BAC78u, 0xFFFFFFFFu);
    pp_st_s16(CNT, 0);
    for (s32 k = 0; k < 0x15; k++) {
        if (row_ok(k) == 0) continue;
        s32 n = pp_ld_s16(CNT);
        pp_st_s16(KIND + 2u * (u32)n, (s16)k);
        pp_st_s16(CNT, (s16)(n + 1));
    }
    CV(0x8038CD14u, "", "fe_track_venue_models", 0);
    s32 mode = pp_ld_s32(MODE);
    if (mode == 3) {
        u8 b = pp_ld_u8(0x801543D8u + 5u * (u32)pp_ld_s8(0x80154628u));
        pp_st_u8(VENUE, b);
        pp_st_s16(SHOWN, (s16)(s8)b);
    } else {
        s32 base = mode == 4 ? 14 : mode == 5 ? 0x12 : mode == 6 ? 6 : 0;
        s32 v = (s32)CI(0x800CDC3Cu, "ii", "func_800CDC3C", 2, A(pp_ld_u32(REC0 + 0x48)), A((u32)mode));
        pp_st_u8(VENUE, (u8)(v + base));
        s32 venue = pp_ld_s8(VENUE);
        pp_st_s16(SHOWN, (s16)venue);
        if (venue_ok(venue) == 0) {
            mode = pp_ld_s32(MODE);
            if (mode == 4) { pp_st_u8(VENUE, 14); pp_st_s16(SHOWN, 14); }
            else if (mode == 5) { pp_st_u8(VENUE, 0x12); pp_st_s16(SHOWN, 0x12); }
            else if (mode == 6) { pp_st_u8(VENUE, 6); pp_st_s16(SHOWN, (s16)pp_ld_s8(VENUE)); }
            else { pp_st_u8(VENUE, 0); pp_st_s16(SHOWN, 0); }
        }
        if (pp_ld_s16(NPL) > 0) {
            s32 p = 0;
            u32 rec = REC0;
            do {
                u32 md = pp_ld_u32(MODE);
                s32 vv = pp_ld_s8(VENUE);
                s32 b2 = md == 4 ? 14 : md == 5 ? 0x12 : md == 6 ? 6 : 0;
                CV(0x800CDAE0u, "iii", "menu_text_input", 3, A(pp_ld_u32(rec + 0x48)), A(md), A((u32)(vv - b2) & 0xFFu));
                p++;
                rec += 0x4C;
            } while (p < pp_ld_s16(NPL));
        }
        u32 s0 = 0x8014611Du;
        for (u32 k = 0x15; k != 0x29; k++, s0++)
            pp_st_u8(s0, (u8)CI(0x800B4B94u, "ii", "reverb_setup", 2, A(pp_ld_u32(REC0 + 0x48)), A(k & 0xFF)));
    }
    CV(0x800C9BE0u, "", "init_state_begin", 0);
    CV(0x800B8374u, "", "particle_lifetime_set", 0);
    CV(0x8038C93Cu, "", "fe_track_screen_objects", 0);
    pp_st_u32(0x803B7CD0u, CI(0x800B37E8u, "iiii", "sound_control", 4, A(0), A(0), A(0x803B7A6Cu), A(0x11)));
    /* 0x800B37E8 spills its a1 (0) into this frame's home slot sp + 4 (sw a1, 0x44 / sh, frame 0x40).
     * That word is the slot 0x8038A820 reads its alpha byte from later in the frame
     * (fe10_track.c stack_residue()): on the set-up frame the ROM's residue is this 0
     * (docs/081 D5: sbs race1p frame 327, byte 0x802F114F; emulator watch of the
     * game-thread slot 0x80031C4C, docs/076 sec. 11). A C callee has no ROM frame,
     * so the spill is mirrored here. */
    pp_st_u32(fp + 4, 0);

    /* the selection's index among the accepted venues */
    {
        s32 i = 0;
        for (s32 v = 0; v < 0x13; v++) {
            if (venue_ok(v) == 0) continue;
            if (v == pp_ld_s8(VENUE)) { pp_st_s16(VIDX, (s16)i); break; }
            i++;
        }
    }
    /* the carousel records */
    {
        f32 f20 = 0.0f;
        s32 i = 0;
        pp_st_s16(VCNT, 0x13);
        for (s32 v = 0; v != 0x13; v++) {
            if (venue_ok(v) == 0) continue;
            s32 n = pp_ld_s16(VIDX);
            u32 rec = CAR + (u32)i * 0x18u;
            pp_st_u8(rec + 0x14, (u8)(i - n));
            s32 a0 = pp_ld_s8(rec + 0x14);
            pp_st_u8(rec + 0, (u8)v);
            if (a0 < 0) pp_st_u8(rec + 0x14, (u8)(a0 + pp_ld_s16(VCNT)));
            s32 cnt = pp_ld_s16(VCNT);
            if (i == n) pp_st_f32(rec + 0x10, 0.0f);
            else if (n < cnt / 2) pp_st_f32(rec + 0x10, (f32)(s32)((u32)n * 100u) + f20);
            else pp_st_f32(rec + 0x10, f20 - (f32)(s32)((u32)(cnt - n) * 100u));
            f20 = f20 - 100.0f;
            f32 x = pp_ld_f32(rec + 0x10);
            pp_st_f32(rec + 8, -5.0f);
            pp_st_f32(rec + 0xC, 0.0f);
            i++;
            pp_st_f32(rec + 4, x);
            s32 w = (s32)((u32)cnt * 100u);
            if (f20 < (f32)(-(w / 2))) f20 = f20 + (f32)w;
        }
    }
    {
        s32 n = pp_ld_s16(VIDX);
        pp_st_f32(0x803BAE10u, 0.0f);
        s32 v = pp_ld_s8(CAR + (u32)n * 0x18u);
        f32 x = pp_ld_f32(0x803B7A20u + 4u * (u32)v);
        pp_st_f32(0x803BAE18u, 0.0f);
        pp_st_f32(0x803BAE14u, x - 5.0f);
        CV(0x8038A634u, "i", "fe_track_8038A634", 1, A(1));
    }
    {
        s32 b = pp_ld_s8(0x80142726u);
        s32 d = b != 0 ? b * 5 : 1;
        s32 v = (s32)pp_ld_u16(0x803BA220u) + d;
        if (v < 0) v += 0x800;
        if (v >= 0x800) v -= 0x800;
        pp_st_s16(0x803BA220u, (s16)v);
        pp_st_s16(0x803BA222u, 0);
    }
    CV(0x800B821Cu, "i", "particle_position_set", 1, A(1));
    CV(0x800B811Cu, "", "Effects_UpdateEmitters", 0);
    CV(0x800B6138u, "", "entity_audio_update", 0);
    pp_st_u8(0x803B7CD4u, 1);
    s32 venue = pp_ld_s8(VENUE);
    pp_st_u32(0x803BAC78u, 0xFFFFFFFFu);
    pp_st_u32(0x803BAC90u, (u32)venue);
    pp_st_f32(0x803BACCCu, 0.0f);
}

/* dispatch entries (origin 'A': image-A ports) */
static PPRet t_setup(const PPArg *a) { PPRet r; memset(&r, 0, sizeof r); (void)a; fe_track_setup(); return r; }
static PPRet t_venue_ok(const PPArg *a) { PPRet r; memset(&r, 0, sizeof r); r.i = (u32)fe_track_venue_ok((s32)a[0].v.i); return r; }
static PPRet t_row_ok(const PPArg *a) { PPRet r; memset(&r, 0, sizeof r); r.i = (u32)fe_track_row_ok((s32)a[0].v.i); return r; }
static PPRet t_objects(const PPArg *a) { PPRet r; memset(&r, 0, sizeof r); (void)a; fe_track_screen_objects(); return r; }
static const PPPortInfo e_setup = { "fe_track_setup", 0x8038DFECu, "", 'v', 32, t_setup, 'A' };
static const PPPortInfo e_venue_ok = { "fe_track_venue_ok", 0x8038B834u, "i", 'i', 32, t_venue_ok, 'A' };
static const PPPortInfo e_row_ok = { "fe_track_row_ok", 0x8038ACB0u, "i", 'i', 32, t_row_ok, 'A' };
static PPRet t_models(const PPArg *a) { PPRet r; memset(&r, 0, sizeof r); (void)a; fe_track_venue_models(); return r; }
static const PPPortInfo e_models = { "fe_track_venue_models", 0x8038CD14u, "", 'v', 32, t_models, 'A' };
static const PPPortInfo e_objects = { "fe_track_screen_objects", 0x8038C93Cu, "", 'v', 32, t_objects, 'A' };
const PPPortInfo *const fe10_tracksetup_entries[] = { &e_setup, &e_venue_ok, &e_row_ok, &e_objects, &e_models, NULL };

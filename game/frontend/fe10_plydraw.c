/* gamecore/frontend/fe10_plydraw.c — the players-screen draw 0x80394DD8
 * (front-end state 0x20, overlay image A; frame 0xA0, saves only ra: it
 * uses s0..s7 / fp / f20..f30 without saving them, its caller reloads what it
 * needs, so no register effect survives), hand-ported 1:1 from the ROM
 * disassembly (tools/playable/mdis.py 0x80394DD8 fn --dump
 * gamecore/frontend/fixtures/players.bin.gz), lane fedraw (docs/076 sec. 11).
 * Called once per player per frame by the players screen 0x8039842C
 * (gamecore/boot/boot_players.c pl_draw). Every value is read from the mirror
 * (no ROM data compiled in; only code immediates appear as literals). ROM
 * order of calls and stores is kept; a value stored and reloaded at once (the
 * clamps) is written once, with its final value (same memory).
 *
 * Implicit interface: the player index p is the low byte (lb, sign-extended)
 * of the caller's outgoing word sp+0 (ROM sp+0xA3 after the frame); here an
 * explicit parameter (the oracle passes it with argregs "sp+0").
 *
 * Data (overlay .data/.bss, read from the mirror):
 *   0x803B470C + 0x580 p  player block B: 22 0x40-byte row entries E[k]:
 *               +0 s32 row type (9 / 7 / other: x offset), +4 object handle,
 *               +6 s16 text handle, +8 f32 highlight, +0xC transform (0x24),
 *               +0x30..+0x38 position, +0x3C u8 alpha. Inside entry 14 / 15 /
 *               17: B+0x384 / +0x386 / +0x388 / +0x38C.. / +0x3B0.. / +0x3BC
 *               (cursor marker), B+0x3C4 / +0x3C6 / +0x3C8 / +0x3CC.. /
 *               +0x3F0.. / +0x3FC (second marker), B+0x448 f32 spin,
 *               B+0x44C transform, B+0x470..+0x478 the block's position
 *   0x803BA868 [p] s32 drawn (0: nothing)    0x803BACE0 [p] s32 sub-state
 *   0x803BA888 [p] s32 snap request (cleared at the end)
 *   0x803BA8A0 [p] / 0x803BA8F8 [p] f32 follow speeds (block / rows)
 *   0x803BAD40 + 14 p  s8 row shown flags   0x803BAD78 [p] s8 rows shown
 *   0x803BAD80 [p] s32 cursor row   0x803BADB8 [p] s8 confirmed
 *   0x803BADC8 [p] s8 sub-state-4 cursor   0x803BADCC / 0x803BADD4 [p] s8
 *   0x803B5D10 scale, 5D14 row pitch, 5D18 x, 5D1C top, 5D20 bottom,
 *   5D24 depth, 5D28 f32; 0x803B5EEC colour word; 0x803B9470.. rodata
 *   (spin step, highlight base, scale, fade rate, highlight max);
 *   0x803B89F4 / 8A04 / 8A0C / 8A1C strings (highlighted / not, two sets)
 * Globals: 0x8002EB94 f32 frame time, 0x80140BDC u8 language, 0x8011418C
 * identity transform.
 *
 * Behaviour: not drawn -> return. Sub-state 1: every entry shown (object
 * 0x8008B0D8 (h, 0, 1 << p) for entries 16, 20, 21; else hidden 0x8008AE8C
 * (h, 1, 0xF)); sub-state 3 (or 4 with 0x803BADD4 / 0x803BADCC [p] == 1):
 * the same with entries 16, 18, 19, 20, 21 shown; 2 / 5 / 6 / 7: all hidden.
 * Otherwise the list: all entries shown, the block spins (0x448) and its
 * position eases toward its target with a clamped follow speed; then 14 rows:
 * highlight eased (row at the cursor and not confirmed: up to the max, else
 * down to 0), x by type, y down the list (row pitch per shown row), each
 * row's y eases too; transform, text (highlighted string when the highlight
 * is above the base), alpha from the y window (255 inside, ramps at the edges,
 * 0 outside or not shown), object shown iff the row is shown with alpha > 0.
 * Row 1 carries a second marker; the cursor row (sub-state 0) the cursor
 * marker. A row y that moved clears the rows' follow speed; the snap request
 * is cleared.
 *
 * fe10-mutate targets: plydraw ; funcs: fe_players_draw */
#include "ported/rt/pp_rt.h"
#include <string.h>

#define CI(addr, sig, lbl, n, ...) pp_call_i(addr, sig, lbl, n, ##__VA_ARGS__)
#define CV(addr, sig, lbl, n, ...) pp_call_v(addr, sig, lbl, n, ##__VA_ARGS__)
#define A pp_ai
#define F pp_ld_f32
#define SF pp_st_f32

#define DT      0x8002EB94u
#define IDMTX   0x8011418Cu
#define LANG    0x80140BDCu
#define K10     0x803B5D10u
#define K14     0x803B5D14u
#define K18     0x803B5D18u
#define K1C     0x803B5D1Cu
#define K20     0x803B5D20u
#define K24     0x803B5D24u

static f32 fabs32(f32 x) { u32 u; memcpy(&u, &x, 4); u &= 0x7FFFFFFFu; memcpy(&x, &u, 4); return x; }

static void show(u32 h, u32 bits) { CV(0x8008B0D8u, "iii", "model_transform_setup", 3, A(h), A(0), A(bits)); }
static void hide(u32 h)           { CV(0x8008AE8Cu, "iii", "model_data_load", 3, A(h), A(1), A(0xF)); }
static void copy3(u32 dst, u32 src) { CI(0x80007C68u, "iii", "memcpy", 3, A(dst), A(src), A(0xC)); }
static u32 text(u32 fp, u32 str)
{
    u32 l = (u32)(s32)(s8)(pp_ld_u8(LANG) - 1);
    pp_st_u32(fp + 0x10, 1);
    return CI(0x800B24ECu, "iiiii", "func_800B24EC", 5, A(str), A(fp + 0x6E), A(0), A(l), A(1));
}

void fe_players_draw(u32 arg)
{
    PP_FRAME_ROM(fp, 0xA0);
    s32 p = (s8)(u8)arg;
    u32 b = 0x803B470Cu + 0x580u * (u32)p, pw = 4u * (u32)p, sub = 0x803BACE0u + pw;
    pp_st_u8(fp + 0x77, 1);
    pp_st_u32(fp + 0x68, pp_ld_u32(0x803B5EECu));
    if (pp_ld_u32(0x803BA868u + pw) == 0) return;
    u32 v0 = pp_ld_u32(sub);
    if (v0 == 1) {
        for (u32 o = 0; o != 0x580; o += 0x40) {
            if (o == 0x400 || o == 0x500 || o == 0x540) show(pp_ld_u32(b + o + 4), 1u << p);
            else hide(pp_ld_u32(b + o + 4));
        }
        return;
    }
    if (v0 == 3 || (v0 == 4 && (pp_ld_s8(0x803BADD4u + (u32)p) == 1 || pp_ld_s8(0x803BADCCu + (u32)p) == 1))) {
        for (u32 o = 0; o != 0x580; o += 0x40) {
            if (o == 0x400 || o == 0x500 || o == 0x540 || o == 0x480 || o == 0x4C0) show(pp_ld_u32(b + o + 4), 1u << p);
            else hide(pp_ld_u32(b + o + 4));
        }
        return;
    }
    if (v0 == 2 || v0 == 5 || v0 == 6 || v0 == 7) {
        for (u32 o = 0; o != 0x580; o += 0x40) hide(pp_ld_u32(b + o + 4));
        return;
    }
    /* the list */
    pp_st_u32(fp + 0x48, 1u << p);
    pp_st_u32(fp + 0x60, pw);
    pp_st_u32(fp + 0x5C, sub);
    for (u32 o = 0; o != 0x580; o += 0x40) show(pp_ld_u32(b + o + 4), pp_ld_u32(fp + 0x48));
    v0 = pp_ld_u32(sub);
    u32 rows = 0x803BAD40u + 14u * (u32)p;
    s32 cnt = 0;
    if (v0 == 0) {
        s32 n = pp_ld_s32(0x803BAD80u + pw);
        for (s32 i = 0; i < n; i++) if (pp_ld_s8(rows + (u32)i) != 0) cnt++;
    } else if (v0 == 4) {
        s32 n = pp_ld_s8(0x803BADC8u + (u32)p);
        for (s32 i = 0; i < n; i++) if (pp_ld_s8(rows + (u32)i) != 0) cnt++;
    }
    f32 f14 = F(K1C);
    f32 f2 = (f32)(pp_ld_s8(0x803BAD78u + (u32)p) - 1);
    f32 f12 = F(K14), f18 = F(K10);
    f32 f0 = f14 - F(K20);
    f32 f22 = (f32)cnt, f24;
    if (f0 < (f2 * f12) * f18) f24 = f14 - (f22 * f0) / f2;
    else f24 = f14 - (f22 * f12) * f18;
    copy3(fp + 0x84, b + 0x470);
    f32 step = F(0x803B9470u);
    f32 a = F(b + 0x448) + step * F(DT);
    SF(b + 0x448, a);
    if (step < F(b + 0x448)) SF(b + 0x448, F(b + 0x448) - step);
    u32 m = b + 0x44C;
    CI(0x80007C68u, "iii", "memcpy", 3, A(m), A(IDMTX), A(0x24));
    {
        f32 k28 = F(0x803B5D28u), k24 = F(K24);
        f18 = F(K10);
        f32 x = (F(K18) * k28) / k24 + -165.0f * f18;
        u32 snap = 0x803BA888u + pw;
        u32 t9 = pp_ld_u32(snap);
        SF(b + 0x478, k28);
        SF(b + 0x470, x);
        SF(b + 0x474, (f24 * k28) / k24);
        pp_st_u32(fp + 0x34, snap);
        if (t9 == 0) {
            f32 f20 = F(fp + 0x88), f16 = F(b + 0x474);
            f32 d = fabs32(f16 - f20);
            u32 sp = 0x803BA8A0u + pw;
            f32 s = F(sp);
            if (s < ((d * 60.0f) * f18) / 10.0f) {
                s = ((d * 60.0f) * f18) / 10.0f;
                f32 hi = 540.0f * f18, lo = 180.0f * f18;
                if (!(s < hi)) s = hi;
                if (!(lo < s)) s = lo;
                SF(sp, s);
            }
            if (s * F(DT) + f20 < f16) SF(b + 0x474, s * F(DT) + f20);
            else if (f16 < f20 - s * F(DT)) SF(b + 0x474, f20 - s * F(DT));
            else SF(sp, 180.0f * f18);
        }
    }
    CV(0x800B5940u, "fi", "func_800B5940", 2, pp_af(F(b + 0x448)), A(m));
    f32 f26 = F(0x803B9474u);
    CV(0x800B5898u, "fi", "func_800B5898", 2, pp_af(f26), A(m));
    CV(0x8008B32Cu, "iif", "func_8008B32C", 3, A(m), A(m), pp_af(F(K10) * F(0x803B9478u)));
    f32 f28 = F(0x803B947Cu);
    f32 f30 = (f22 * F(K14)) * F(K10) + f24;
    f32 zero = 0.0f;
    f24 = F(0x803B9480u);
    pp_st_u32(fp + 0x28, b + 0xC);
    pp_st_u32(fp + 0x30, b + 0x30);
    u32 s4 = b;
    for (s32 k = 0; k != 14; k++) {
        u32 e = b + 0x40u * (u32)k, flag = rows + (u32)k;
        u32 snap = pp_ld_u32(fp + 0x34);
        v0 = pp_ld_u32(sub);
        int sel = 0;
        if (v0 == 0) sel = k == pp_ld_s32(0x803BAD80u + pw);
        else if (v0 == 4) sel = k == pp_ld_s8(0x803BADC8u + (u32)p);
        if (sel && pp_ld_s8(0x803BADB8u + (u32)p) == 0) {
            f32 h = F(e + 8);
            if (h < f24) h = h + f28 * F(DT);
            if (f24 < h) h = f24;
            if (pp_ld_u32(snap) != 0) h = f24;
            SF(e + 8, h);
        } else {
            f32 h = F(e + 8);
            if (zero < h) h = h - f28 * F(DT);
            if (h < zero) h = zero;
            if (pp_ld_u32(snap) != 0) h = zero;
            SF(e + 8, h);
        }
        copy3(fp + 0x84, pp_ld_u32(fp + 0x30));
        s32 ty = pp_ld_s32(e);
        f18 = F(K10);
        if (ty == 9) SF(e + 0x30, zero * f18 + F(K18));
        else if (ty == 7) SF(e + 0x30, -80.0f * f18 + F(K18));
        else SF(e + 0x30, -120.0f * f18 + F(K18));
        SF(e + 0x34, f30);
        SF(e + 0x38, F(K24));
        if (pp_ld_u32(snap) == 0) {
            f32 f20 = F(fp + 0x88), y = F(e + 0x34);
            f32 d = fabs32(y - f20);
            u32 sp = 0x803BA8F8u + pw;
            f32 s = F(sp);
            if (s < (d * 60.0f) / 10.0f) {
                s = (d * 60.0f) / 10.0f;
                f32 hi = 540.0f * f18, lo = 180.0f * f18;
                if (!(s < hi)) s = hi;
                if (!(lo < s)) s = lo;
                SF(sp, s);
            }
            if (s * F(DT) + f20 < y) { pp_st_u8(fp + 0x77, 0); SF(e + 0x34, s * F(DT) + f20); }
            else if (y < f20 - s * F(DT)) { pp_st_u8(fp + 0x77, 0); SF(e + 0x34, f20 - s * F(DT)); }
        }
        CV(0x8008B32Cu, "iif", "func_8008B32C", 3, A(IDMTX), A(pp_ld_u32(fp + 0x28)), pp_af(f18));
        CV(0x800B5898u, "fi", "func_800B5898", 2, pp_af(F(e + 8) - f26), A(pp_ld_u32(fp + 0x28)));
        s4 = text(fp, f26 < F(e + 8) ? 0x803B89F4u : 0x803B8A04u);
        CV(0x8008D870u, "iii", "func_8008D870", 3, A((u32)(s32)pp_ld_s16(e + 6)), A(s4), A(0xFFFFFFFFu));
        {
            f32 top = F(K1C), w = F(K14) * F(K10), y = F(e + 0x34);
            u8 al;
            if (top + w < y) al = 0;
            else {
                f32 bot = F(K20);
                if (y < bot - w) al = 0;
                else if (top < y) al = pp_f2i_u8((f64)(255.0f - ((y - top) * 255.0f) / w));
                else if (y < bot) al = pp_f2i_u8((f64)(255.0f - ((bot - y) * 255.0f) / w));
                else al = 0xFF;
            }
            pp_st_u8(e + 0x3C, al);
        }
        if (pp_ld_s8(flag) == 0) pp_st_u8(e + 0x3C, 0);
        pp_st_u8(fp + 0x6B, pp_ld_u8(e + 0x3C));
        CV(0x8008E06Cu, "ii", "func_8008E06C", 2, A((u32)(s32)pp_ld_s16(e + 6)), A(fp + 0x68));
        if (pp_ld_s8(flag) != 0 && pp_ld_u8(e + 0x3C) != 0) show(pp_ld_u32(e + 4), pp_ld_u32(fp + 0x48));
        else hide(pp_ld_u32(e + 4));
        if (k == 1) {
            f18 = F(K10);
            SF(b + 0x3F0, 160.0f * f18 + F(K18));
            SF(b + 0x3F4, F(e + 0x34));
            SF(b + 0x3F8, F(e + 0x38));
            SF(b + 0x3C8, F(e + 8));
            CV(0x8008B32Cu, "iif", "func_8008B32C", 3, A(IDMTX), A(b + 0x3CC), pp_af(f18));
            CV(0x800B5898u, "fi", "func_800B5898", 2, pp_af(F(b + 0x3C8) - f26), A(b + 0x3CC));
            CV(0x8008D870u, "iii", "func_8008D870", 3, A((u32)(s32)pp_ld_s16(b + 0x3C6)), A(s4), A(0xFFFFFFFFu));
            pp_st_u8(b + 0x3FC, pp_ld_u8(e + 0x3C));
            CV(0x8008E06Cu, "ii", "func_8008E06C", 2, A((u32)(s32)pp_ld_s16(b + 0x3C6)), A(fp + 0x68));
            if (pp_ld_s8(flag) != 0 && pp_ld_u8(e + 0x3C) != 0) show(pp_ld_u32(b + 0x3C4), pp_ld_u32(fp + 0x48));
            else hide(pp_ld_u32(b + 0x3C4));
        } else {
            s32 cur = 0;
            int z = pp_ld_u32(pp_ld_u32(fp + 0x5C)) != 0;
            if (!z) {
                cur = pp_ld_s32(0x803BAD80u + pp_ld_u32(fp + 0x60));
                if (cur != 0 && (cur < 3 || !(cur < 11))) z = 1;
            }
            if (z) {
                SF(b + 0x388, zero);
                hide(pp_ld_u32(b + 0x384));
            } else if (k == cur) {
                f18 = F(K10);
                SF(b + 0x3B0, 120.0f * f18 + F(K18));
                SF(b + 0x3B4, F(e + 0x34));
                SF(b + 0x3B8, F(e + 0x38));
                f32 h = F(b + 0x388);
                if (pp_ld_s8(0x803BADB8u + (u32)p) != 0) {
                    if (h < f24) h = h + f28 * F(DT);
                    if (f24 < h) h = f24;
                    if (pp_ld_u32(pp_ld_u32(fp + 0x34)) != 0) h = f24;
                } else {
                    if (zero < h) h = h - f28 * F(DT);
                    if (h < zero) h = zero;
                    if (pp_ld_u32(pp_ld_u32(fp + 0x34)) != 0) h = zero;
                }
                SF(b + 0x388, h);
                CV(0x8008B32Cu, "iif", "func_8008B32C", 3, A(IDMTX), A(b + 0x38C), pp_af(f18));
                CV(0x800B5898u, "fi", "func_800B5898", 2, pp_af(F(b + 0x388) - f26), A(b + 0x38C));
                s4 = text(fp, f26 < F(b + 0x388) ? 0x803B8A0Cu : 0x803B8A1Cu);
                CV(0x8008D870u, "iii", "func_8008D870", 3, A((u32)(s32)pp_ld_s16(b + 0x386)), A(s4), A(0xFFFFFFFFu));
                pp_st_u8(b + 0x3BC, pp_ld_u8(e + 0x3C));
                CV(0x8008E06Cu, "ii", "func_8008E06C", 2, A((u32)(s32)pp_ld_s16(b + 0x386)), A(fp + 0x68));
                if (pp_ld_s8(flag) != 0 && pp_ld_u8(e + 0x3C) != 0) show(pp_ld_u32(b + 0x384), pp_ld_u32(fp + 0x48));
                else { SF(b + 0x388, zero); hide(pp_ld_u32(b + 0x384)); }
            }
        }
        if (pp_ld_s8(flag) == 1) f30 = f30 - F(K14) * F(K10);
        pp_st_u32(fp + 0x28, pp_ld_u32(fp + 0x28) + 0x40);
        pp_st_u32(fp + 0x30, pp_ld_u32(fp + 0x30) + 0x40);
    }
    if (pp_ld_s8(fp + 0x77) == 1) SF(0x803BA8F8u + pp_ld_u32(fp + 0x60), zero);
    pp_st_u32(pp_ld_u32(fp + 0x34), 0);
}

#define RET0 PPRet r; memset(&r, 0, sizeof r)
static PPRet t_plydraw(const PPArg *a) { RET0; fe_players_draw(a[0].v.i); return r; }
static const PPPortInfo pd_80394DD8 = { "fe_players_draw", 0x80394DD8u, "i", 'v', 32, t_plydraw, 'A' };
const PPPortInfo *const fe10_plydraw_entries[] = { &pd_80394DD8, NULL };

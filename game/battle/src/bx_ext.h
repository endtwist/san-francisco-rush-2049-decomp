/* bx_ext.h — calls from the battle/ovl2 decomp into code that is NOT (yet)
 * decompiled in gamecore/battle (mostly main-image services: object pools,
 * sound, model/transform, math helpers).
 *
 * Every such call goes through ONE dispatch point, bx_ext_invoke(), with the
 * callee's ROM address and its O32 argument registers:
 *   - production build (prod/bx_ext_pp.c, compiled into
 *     gamecore/ported/hand/battle_adapters.c): gamecore/ported's pp_call, i.e.
 *     hand port > generated/override port > host shim (docs/068 sec. 4);
 *   - test build (test/bx_ext_oracle.c): executes the ORIGINAL MIPS callee from
 *     the RDRAM dump in the oracle interpreter, so a decompiled caller can be
 *     diffed against the ROM end-to-end.
 * Argument contracts below come from the call sites' register setup in the
 * disassembly (tools/battle/disasm.py); names are descriptive, not original.
 */
#ifndef BX_EXT_H
#define BX_EXT_H
#include "bx_mem.h"

typedef struct BxArgs {
    u32 a[4];          /* $a0-$a3 */
    u32 stk[6];        /* outgoing stack args at caller sp+0x10.. */
    int nstk;
    u32 f12, f14;      /* raw float-register bits */
} BxArgs;

typedef struct BxRet { u32 v0; u32 f0; } BxRet;

BxRet bx_ext_invoke(u32 addr, const BxArgs *args);

/* Integration hook: route a ROM address to a native implementation. */
typedef BxRet (*bx_ext_impl_fn)(const BxArgs *args);
void bx_ext_set_impl(u32 addr, bx_ext_impl_fn fn);

static inline BxArgs bx_args0(void) { BxArgs a; memset(&a, 0, sizeof a); return a; }

static inline u32 ext_call4(u32 addr, u32 a0, u32 a1, u32 a2, u32 a3)
{
    BxArgs a = bx_args0();
    a.a[0] = a0; a.a[1] = a1; a.a[2] = a2; a.a[3] = a3;
    return bx_ext_invoke(addr, &a).v0;
}

/* ---- main-image callees used by image B (ROM address = name) ---- */

/* 0x8008E3C0: pool allocate (a0 = pool header); returns node or 0. */
static inline u32 ext_8008E3C0_pool_alloc(u32 pool) { return ext_call4(0x8008E3C0, pool, 0, 0, 0); }
/* 0x800AFA84: pool free (a0 = pool header, a1 = node). */
static inline void ext_800AFA84_pool_free(u32 pool, u32 node) { ext_call4(0x800AFA84, pool, node, 0, 0); }
/* 0x80090254: release/stop handle (a0 = s16 handle). */
static inline void ext_80090254(s32 h) { ext_call4(0x80090254, (u32)h, 0, 0, 0); }
/* 0x8008E398: create scene object (a0 res, a1 transform ptr or 0, a2, a3). */
static inline u32 ext_8008E398(u32 res, u32 xf, u32 a2, u32 a3) { return ext_call4(0x8008E398, res, xf, a2, a3); }
/* 0x800B0550: pool/struct init (a0, a1, a2 = stride, a3 = count, sp+0x10). */
static inline void ext_800B0550(u32 a0, u32 a1, u32 a2, u32 a3, u32 s10)
{
    BxArgs a = bx_args0();
    a.a[0] = a0; a.a[1] = a1; a.a[2] = a2; a.a[3] = a3; a.stk[0] = s10; a.nstk = 1;
    bx_ext_invoke(0x800B0550, &a);
}
/* 0x800C55E4: kill credit (killer car idx, victim car idx, 1). */
static inline void ext_800C55E4(s32 a, s32 b, s32 c) { ext_call4(0x800C55E4, (u32)a, (u32)b, (u32)c, 0); }
/* 0x800A61B0: 3x3 row transform: out[r] = v.x*m[r*3+0]+... (in, out, mtx). */
static inline void ext_800A61B0(u32 in, u32 out, u32 m) { ext_call4(0x800A61B0, in, out, m, 0); }
/* 0x8008C768: atan2-style angle (f12, f14) -> f0. */
static inline f32 ext_8008C768(f32 x, f32 z)
{
    BxArgs a = bx_args0(); a.f12 = f2u(x); a.f14 = f2u(z);
    return u2f(bx_ext_invoke(0x8008C768, &a).f0);
}
/* 0x800F7E30: battle score matrix: s8 D_80149428[a*4 + b] += c. */
static inline void ext_800F7E30(s32 a, s32 b, s32 c) { ext_call4(0x800F7E30, (u32)a, (u32)b, (u32)c, 0); }
/* 0x8008D6B0: copy 3x3 matrix (a0 = src, a1 = dst). */
static inline void ext_8008D6B0_mtx_copy(u32 src, u32 dst) { ext_call4(0x8008D6B0, src, dst, 0, 0); }
/* 0x80090F44: in-place 3x3 matrix rotation by f12 radians (a1 = mtx); axis not yet established. */
static inline void ext_80090F44_rot(f32 ang, u32 m)
{
    BxArgs a = bx_args0(); a.f12 = f2u(ang); a.a[1] = m; bx_ext_invoke(0x80090F44, &a);
}
/* 0x80090E9C: in-place 3x3 matrix rotation by f12 radians (a1 = mtx); second axis, not yet established. */
static inline void ext_80090E9C_rot(f32 ang, u32 m)
{
    BxArgs a = bx_args0(); a.f12 = f2u(ang); a.a[1] = m; bx_ext_invoke(0x80090E9C, &a);
}
/* 0x8008E06C: set scene-object colour (a0 = s16 handle, a1 -> RGBA word). */
static inline void ext_8008E06C_obj_color(s32 h, u32 rgba) { ext_call4(0x8008E06C, (u32)h, rgba, 0, 0); }

static inline u32 ext_callN(u32 addr, u32 a0, u32 a1, u32 a2, u32 a3, int n, const u32 *stk)
{
    BxArgs a = bx_args0();
    a.a[0] = a0; a.a[1] = a1; a.a[2] = a2; a.a[3] = a3;
    for (int i = 0; i < n; i++) a.stk[i] = stk[i];
    a.nstk = n;
    return bx_ext_invoke(addr, &a).v0;
}
/* Main-image services used by the weapon update 0x8038E114 (contracts from
 * its call sites; semantics labelled only where established). */
static inline void ext_8008D870(s32 h, u32 p, s32 a2) { ext_call4(0x8008D870, (u32)h, p, (u32)a2, 0); }
static inline void ext_800B61A8_sound(u32 id, s32 car, s32 a2, s32 a3) { ext_call4(0x800B61A8, id, (u32)car, (u32)a2, (u32)a3); }
static inline void ext_8008B32C(u32 a0, u32 a1, f32 s) { ext_call4(0x8008B32C, a0, a1, f2u(s), 0); }
static inline u32 ext_800ADD58_raycast(u32 from, u32 to, u32 out, f32 radius, u32 s10, u32 s14)
{ u32 st[2] = { s10, s14 }; return ext_callN(0x800ADD58, from, to, out, f2u(radius), 2, st); }
static inline void ext_800ABCC8(u32 name, s32 a1, u32 pos, u32 a3, u32 s10, u32 s14, u32 s18)
{ u32 st[3] = { s10, s14, s18 }; ext_callN(0x800ABCC8, name, (u32)a1, pos, a3, 3, st); }
static inline void ext_8009E820(u32 a0, u32 a1, u32 a2) { ext_call4(0x8009E820, a0, a1, a2, 0); }
static inline void ext_800AF06C(u32 pos, u32 a1, f32 a2, u32 a3) { ext_call4(0x800AF06C, pos, a1, f2u(a2), a3); }
static inline f32 ext_8008B2E4(f32 x)
{ BxArgs a = bx_args0(); a.f12 = f2u(x); return u2f(bx_ext_invoke(0x8008B2E4, &a).f0); }
static inline void ext_800AEFE0(u32 a0, u32 a1, u32 a2, u32 a3, const u32 st6[6]) { ext_callN(0x800AEFE0, a0, a1, a2, a3, 6, st6); }
static inline void ext_800B24EC(u32 a0, u32 a1, u32 a2, s32 a3, u32 s10)
{ u32 st[1] = { s10 }; ext_callN(0x800B24EC, a0, a1, a2, (u32)a3, 1, st); }
static inline u32 ext_800A78BC(u32 a0, u32 a1, u32 a2, u32 a3, u32 s10, u32 s14)
{ u32 st[2] = { s10, s14 }; return ext_callN(0x800A78BC, a0, a1, a2, a3, 2, st); }
/* 0x8009EA68: in-place 3x3 matrix rotation by f12 (a1 = mtx); third helper. */
static inline void ext_8009EA68_rot(f32 ang, u32 m)
{ BxArgs a = bx_args0(); a.f12 = f2u(ang); a.a[1] = m; bx_ext_invoke(0x8009EA68, &a); }
/* 0x8008D0C0: release scene object (a0 = handle word). */
static inline void ext_8008D0C0(u32 h) { ext_call4(0x8008D0C0, h, 0, 0, 0); }
/* 0x8008C074: update scene-object colour/params (a0 = handle, a1-a3, sp10 -> RGBA, sp14, sp18). */
static inline void ext_8008C074(u32 h, u32 a1, u32 a2, u32 a3, u32 s10, u32 s14, u32 s18)
{ u32 st[3] = { s10, s14, s18 }; ext_callN(0x8008C074, h, a1, a2, a3, 3, st); }
/* 0x800AF5E0: allocate HUD sprite/object (a0..a3, sp10..sp18) -> handle. */
static inline u32 ext_800AF5E0(u32 a0, u32 a1, u32 a2, u32 a3, u32 s10, u32 s14, u32 s18)
{ u32 st[3] = { s10, s14, s18 }; return ext_callN(0x800AF5E0, a0, a1, a2, a3, 3, st); }
/* 0x8008D6FC: set object offset (a0 = s16 handle, a1 -> f32[3], a2). */
static inline void ext_8008D6FC(s32 h, u32 v, u32 a2) { ext_call4(0x8008D6FC, (u32)h, v, a2, 0); }
/* 0x80092E2C: resolve named resource (a0 = name ptr, a1, a2 = s8 bank, a3) -> handle. */
static inline u32 ext_80092E2C(u32 name, u32 a1, s32 a2, u32 a3) { return ext_call4(0x80092E2C, name, a1, (u32)a2, a3); }
/* 0x800B358C: stop a looping sound (a0 = handle). */
static inline void ext_800B358C(u32 h) { ext_call4(0x800B358C, h, 0, 0, 0); }
/* 0x800FEA00: pickup feedback (a0 = table word, a1 = player, a2 -> pos, a3). */
static inline void ext_800FEA00(u32 a0, s32 a1, u32 a2, u32 a3) { ext_call4(0x800FEA00, a0, (u32)a1, a2, a3); }
/* 0x8008AE8C: set object model/visibility (a0 = handle, a1, a2). */
static inline void ext_8008AE8C(u32 h, u32 a1, u32 a2) { ext_call4(0x8008AE8C, h, a1, a2, 0); }
/* 0x80090770: set object sprite/model id (a0 = s16 handle, a1 = u16 id). */
static inline void ext_80090770(s32 h, u32 id) { ext_call4(0x80090770, (u32)h, id, 0, 0); }
/* 0x8008B0D8: object transform/visibility setup (a0 = handle, a1, a2). */
static inline void ext_8008B0D8(u32 h, u32 a1, u32 a2) { ext_call4(0x8008B0D8, h, a1, a2, 0); }
/* 0x80097470: heap allocate (a0, a1 = bytes) -> address. */
static inline u32 ext_80097470_alloc(u32 a0, u32 size) { return ext_call4(0x80097470, a0, size, 0, 0); }
/* Front-end/HUD text primitives (names per docs/027): */
/* 0x800B65B4 ui_text_frame_begin (f12) */
static inline void ext_800B65B4_text_begin(f32 a) { BxArgs x = bx_args0(); x.f12 = f2u(a); bx_ext_invoke(0x800B65B4, &x); }
/* 0x800B42F0 set_font_size (a0) */
static inline void ext_800B42F0_font_size(u32 a) { ext_call4(0x800B42F0, a, 0, 0, 0); }
/* 0x800B669C text mode (a0, a1) */
static inline void ext_800B669C(u32 a, u32 b) { ext_call4(0x800B669C, a, b, 0, 0); }
/* 0x800B4360 sprintf-like (a0 = buf, a1 = fmt, a2 = value) */
static inline void ext_800B4360_sprintf(u32 buf, u32 fmt, u32 v) { ext_call4(0x800B4360, buf, fmt, v, 0); }
/* 0x800B74A0 set_text_color (a0) */
static inline void ext_800B74A0_text_color(u32 c) { ext_call4(0x800B74A0, c, 0, 0, 0); }
/* 0x800B71D4 draw_text (a0 = s16 x, a1 = s16 y, a2 = str) */
static inline void ext_800B71D4_draw_text(s32 x, s32 y, u32 s) { ext_call4(0x800B71D4, (u32)x, (u32)y, s, 0); }
/* 0x800B37E8: start HUD/sound sequence (a0, a1, a2 = script ptr, a3) -> handle. */
static inline u32 ext_800B37E8(u32 a0, u32 a1, u32 a2, u32 a3) { return ext_call4(0x800B37E8, a0, a1, a2, a3); }
/* 0x800B3FA4: text width (a0 = str, a1). 0x800B3F50: line height (docs/027). */
static inline s32 ext_800B3FA4_text_width(u32 str, s32 a1) { return (s32)ext_call4(0x800B3FA4, str, (u32)a1, 0, 0); }
static inline s32 ext_800B3F50_line_height(void) { return (s32)ext_call4(0x800B3F50, 0, 0, 0, 0); }
/* 0x800B3B4C: create HUD box (x0, y0, x1, y1, sp10..sp1C) -> handle. */
static inline u32 ext_800B3B4C(s32 x0, s32 y0, s32 x1, s32 y1, u32 s10, u32 s14, u32 s18, u32 s1c)
{ u32 st[4] = { s10, s14, s18, s1c }; return ext_callN(0x800B3B4C, (u32)x0, (u32)y0, (u32)x1, (u32)y1, 4, st); }
/* 0x800DC794: attach HUD box (a0 = handle, a1, a2). */
static inline void ext_800DC794(u32 h, u32 a1, u32 a2) { ext_call4(0x800DC794, h, a1, a2, 0); }
/* 0x80004990: libc sprintf (boot image) (a0 = buf, a1 = fmt, a2 = value). */
static inline void ext_80004990_sprintf(u32 buf, u32 fmt, u32 v) { ext_call4(0x80004990, buf, fmt, v, 0); }
/* 0x800BE078: draw text in a box (x, y, w, h, sp10, sp14, sp18 = str). */
static inline void ext_800BE078(s32 x, s32 y, u32 w, u32 h, u32 s10, u32 s14, u32 s18)
{ u32 st[3] = { s10, s14, s18 }; ext_callN(0x800BE078, (u32)x, (u32)y, w, h, 3, st); }
#endif

/*
 * texanim — per-track texture animation: UV scroll, palette cycling and flipbooks.
 *
 * Scrolling water and similar surfaces work by rewriting G_SETTILESIZE (0xF2)
 * commands in a texture display list (tex_dl_scroll); flipbooks patch the
 * G_SETTIMG (0xFD) image address (tex_dl_set_image) or swap the display list
 * pointer. The state lives in two per-track tables: scroll and palette entries
 * at 0x8011A840[track] (20 bytes each) and flipbook entries at 0x8011A31C[track].
 * The G_DL word 0xDE01xxxx is the standard F3DEX2 "branch, no push" and is not
 * a scroll command.
 *
 * tex_dl_set_image(dl, img) puts img in the first G_SETTIMG of the list.
 * tex_dl_scroll(dl, s, t, lrs, lrt) rewrites every G_SETTILESIZE up to the end
 * of the list (a negative argument leaves that field); the first tile's size is
 * remembered and for each later, smaller mip tile the offset is halved until
 * it fits. tex_anim_update(ticks) runs once per frame. Part one walks the
 * scroll table: the entry timer (+0xC) counts down by the frame time and, when
 * it expires, is re-armed by rate * 0.0333333 and the entry type runs (0/1
 * rotate the palette right/left over [a, b]; 2/3 swap or 3-way rotate blocks;
 * 4, 5, 6 a fixed three-colour light sequence; 7/8 chase lights; 9/10 UV scroll
 * in s/t: cur += step * ticks, wrapped by period, tile offset = cur >> 2).
 * Part two walks the flipbook table and advances the frame by direction. ticks
 * is the u32 at 0x8002EB98 as it is when the ROM calls the function, and the
 * caller must supply it.
 *
 * ROM: 0x800BD080 (132 bytes)  tex_dl_set_image
 * ROM: 0x800BD104 (452 bytes)  tex_dl_scroll
 * ROM: 0x800BD2C8 (1884 bytes)  tex_anim_update
 */
#include "objects.h"

#define RF(a)      gc_rf32(a)
#define WF(a, v)   gc_wf32((a), (v))
#define R32(a)     gc_r32(a)
#define W32(a, v)  gc_w32((a), (v))
#define RS16(a)    gc_rs16(a)
#define R16(a)     gc_r16(a)
#define W16(a, v)  gc_w16((a), (u16)(v))

/* skip rule shared by the two DL walkers: vertex/tri opcodes and other
 * non-RDP commands are stepped over without inspection */
static int dl_skip(u32 op)
{
    u32 c = op & 0xC0;
    if (c == 0x40 || c == 0x80) return 1;
    if (op >= 9 && op < 0x40) return 1;
    if (op >= 0xC0 && op < 0xD6) return 1;
    return 0;
}

/* ---------------------------------------------------------------------------
 * 0x800BD080 tex_dl_set_image(dl, img), 0x84 B: first G_SETTIMG (0xFD) in
 * the DL gets w1 = img; stops at G_ENDDL.
 * -------------------------------------------------------------------------*/
void tex_dl_set_image(u32 dl, u32 img)
{
    for (u32 a = dl;; a += 8) {
        u32 op = R32(a) >> 24;
        if (dl_skip(op)) continue;
        if (op == 0xFD) { W32(a + 4, img); return; }
        if (op == 0xDF) return;
    }
}

/* ---------------------------------------------------------------------------
 * 0x800BD104 tex_dl_scroll(dl, uls, ult, lrs, lrt), 0x1C4 B: rewrite every
 * G_SETTILESIZE (0xF2) up to G_ENDDL. Negative argument = leave field. The
 * first tile's (size+4) is remembered; for each later, smaller tile (mip
 * level) the offset is halved until it fits (sizes from w1 lrs/lrt + 4).
 * -------------------------------------------------------------------------*/
void tex_dl_scroll(u32 dl, s32 s, s32 t, s32 lrs, s32 lrt)
{
    s32 vs = -1, vt = -1;
    for (u32 a = dl;; a += 8) {
        u32 w0 = R32(a), op = w0 >> 24;
        if (dl_skip(op)) continue;
        if (op != 0xF2) { if (op == 0xDF) return; continue; }
        if (s >= 0) {
            s32 sz = (s32)((R32(a + 4) & 0x00FFF000u) >> 12) + 4;
            if (vs < 0) vs = sz;
            else while (sz < vs) { vs >>= 1; s >>= 1; }
            W32(a, (w0 & 0xFF000FFFu) | ((u32)s << 12));
        }
        if (t >= 0) {
            s32 sz = (s32)(R32(a + 4) & 0xFFFu) + 4;
            w0 = R32(a);
            if (vt < 0) vt = sz;
            else while (sz < vt) { vt >>= 1; t >>= 1; }
            W32(a, (w0 & 0xFFFFF000u) | (u32)t);
        }
        if (lrs >= 0) W32(a + 4, (R32(a + 4) & 0xFF000FFFu) | ((u32)lrs << 12));
        if (lrt >= 0) W32(a + 4, (R32(a + 4) & 0xFFFFF000u) | (u32)lrt);
    }
}

/* palette helpers (cases 0-8 operate on a u16 RGBA5551 TLUT at e+0x10) */
#define TAB(i) (tab + (u32)((s32)(i) * 2))

/* ---------------------------------------------------------------------------
 * 0x800BD2C8 tex_anim_update(void), 1884 B — once per game frame.
 * Part 1: table 0x8011A840[track] (entry 0x14: name*, s16 cur/a @4,
 *   s16 period/b @6, s8 step/c @8, u8 type @9, s16 rate @A, f32 timer @C,
 *   ptr @10 [TLUT or texture DL]). timer -= dt; when <= 0 it is re-armed by
 *   rate*0.0333333 (0x80123E28) and the type handler runs:
 *     0/1 rotate palette right/left over [a,b]; 2/3 swap / 3-way rotate
 *     blocks; 4/5/6 fixed 3-colour light sequence (type chain 4->6->5->4?);
 *     7/8 chase lights; 9/10 UV scroll s/t: cur += step*ticks (wrap by
 *     period, s16), tile offset = cur>>2 via tex_dl_scroll.
 * Part 2: table 0x8011A31C[track] (entry 0x14: s16 nframes @0, s16 txhd @2,
 *   s16 dir @4, s16 cur @6, f32 timer @8, f32 period @C, frames* @10;
 *   frame 12 B: name*, TXHD*, image) — flipbook via G_SETTIMG patch (or DL
 *   pointer swap when TXHD+0x1C bit 27).
 * `ticks` = the u32 at 0x8002EB98 at the moment of the call (2 there); the
 *   word holds a running counter at other times, so the caller supplies it.
 * -------------------------------------------------------------------------*/
void tex_anim_update(u32 ticks)
{
    if ((R32(OBJ_G_GATE_A) & 8) && gc_rs8(0x80156994u) == 0) return;
    s8 trk = gc_rs8(0x8014978Cu);
    u32 e = R32(0x8011A840u + (u32)(trk * 4));
    if (e != 0 && R32(e) != 0) {
        for (;;) {
            f32 tm = RF(e + 0x0C) - RF(OBJ_G_DT);
            WF(e + 0x0C, tm);
            tm = RF(e + 0x0C);
            if (!(0.0f < tm)) {
                s16 rate = RS16(e + 0x0A);
                u8 type = gc_r8(e + 9);
                u32 tab = R32(e + 0x10);
                f32 add = (f32)rate * RF(0x80123E28u);
                WF(e + 0x0C, tm + add);
                s16 a, b; s8 c; s32 n, i;
                u16 x, y;
                switch (type) {
                case 0:
                    b = RS16(e + 6); a = RS16(e + 4);
                    x = R16(TAB(b));
                    for (i = b - 1; !(i < RS16(e + 4)); i--) W16(TAB(i + 1), R16(TAB(i)));
                    W16(TAB(RS16(e + 4)), x);
                    break;
                case 1:
                    a = RS16(e + 4);
                    x = R16(TAB(a));
                    for (i = a + 1; !(RS16(e + 6) < i); i++) W16(TAB(i - 1), R16(TAB(i)));
                    W16(TAB(RS16(e + 6)), x);
                    break;
                case 2:
                    b = RS16(e + 6); a = RS16(e + 4); c = gc_rs8(e + 8);
                    n = b - a + c + 1;
                    if (b < a) break;
                    for (i = a; !(RS16(e + 6) < i); i++) {
                        x = R16(TAB(i)); y = R16(TAB(i + n));
                        W16(TAB(i), y); W16(TAB(i + n), x);
                    }
                    break;
                case 3:
                    b = RS16(e + 6); a = RS16(e + 4); c = gc_rs8(e + 8);
                    n = b - a + c + 1;
                    if (b < a) break;
                    for (i = a; !(RS16(e + 6) < i); i++) {
                        x = R16(TAB(i));
                        W16(TAB(i), R16(TAB(i + n)));
                        W16(TAB(i + n), R16(TAB(i + 2 * n)));
                        W16(TAB(i + 2 * n), x);
                    }
                    break;
                case 4:
                    a = RS16(e + 4);
                    W16(TAB(a + 2), 0x0141); W16(TAB(RS16(e + 4) + 1), 0x2941);
                    W16(TAB(RS16(e + 4)), 0xF801);
                    gc_w8(e + 9, 6); WF(e + 0x0C, 10.5f);
                    break;
                case 5:
                    a = RS16(e + 4);
                    W16(TAB(a + 2), 0x0141); W16(TAB(RS16(e + 4) + 1), 0xFFC1);
                    W16(TAB(RS16(e + 4)), 0x2801);
                    gc_w8(e + 9, 4); WF(e + 0x0C, 0.5f);
                    break;
                case 6:
                    a = RS16(e + 4);
                    W16(TAB(a + 2), 0x07C1); W16(TAB(RS16(e + 4) + 1), 0x2941);
                    W16(TAB(RS16(e + 4)), 0x2801);
                    gc_w8(e + 9, 5); WF(e + 0x0C, 10.0f);
                    break;
                case 7: {
                    s32 v = gc_rs8(e + 8);
                    if (v < 10) { W16(TAB(v), 0xF001); v = gc_rs8(e + 8); }
                    else if (!(v < 21)) {
                        for (i = 0; i < 10; i++) W16(TAB(i), 0x3085);
                        gc_w8(e + 8, 0xFF); v = gc_rs8(e + 8);
                    }
                    gc_w8(e + 8, (u8)(v + 1));
                    break; }
                case 8: {
                    s32 v = gc_rs8(e + 8);
                    if (v == 0) { W16(TAB(v + 7), 0xCE73); v = gc_rs8(e + 8); }
                    else if (v < 8) {
                        W16(TAB(v - 1), 0xF141);
                        W16(TAB(gc_rs8(e + 8) + 7), 0xCE73);
                        v = gc_rs8(e + 8);
                    } else if (!(v < 23)) {
                        for (i = 0; i < 7; i++) W16(TAB(i), 0x3001);
                        for (i = 7; i < 15; i++) W16(TAB(i), 0x1085);
                        gc_w8(e + 8, 0xFF); v = gc_rs8(e + 8);
                    }
                    gc_w8(e + 8, (u8)(v + 1));
                    break; }
                case 9:
                case 10: {
                    c = gc_rs8(e + 8);
                    W16(e + 4, (u16)(RS16(e + 4) + (s32)((u32)(s32)c * ticks)));
                    s32 cur = RS16(e + 4);
                    if (cur < 0) W16(e + 4, cur + RS16(e + 6));
                    else if (!(cur < RS16(e + 6))) W16(e + 4, cur - RS16(e + 6));
                    cur = RS16(e + 4);
                    if (type == 9) tex_dl_scroll(tab, cur >> 2, -1, -1, -1);
                    else           tex_dl_scroll(tab, -1, cur >> 2, -1, -1);
                    break; }
                default:
                    break;
                }
            }
            u32 nxt = R32(e + 0x14);
            e += 0x14;
            if (nxt == 0) break;
        }
    }

    /* ---- part 2: flipbooks (0x800BD8B4..) ---- */
    trk = gc_rs8(0x8014978Cu);
    u32 f = R32(0x8011A31Cu + (u32)(trk * 4));
    if (f == 0 || RS16(f) == 0) return;
    for (;;) {
        int skip = 0;
        if (gc_rs8(0x80156994u) == 0) {
            s8 tk = gc_rs8(0x8014978Cu);
            if (tk >= 0 && tk < 6 && R32(f + 0x10) == 0x8011905Cu) skip = 1;
        }
        if (!skip) {
            f32 tm = RF(f + 8) - RF(OBJ_G_DT);
            WF(f + 8, tm);
            if (RF(f + 8) <= 0.0f) {
                WF(f + 8, RF(f + 0x0C));
                s16 cur;
                if (RS16(f + 4) != 0) {
                    W16(f + 6, RS16(f + 6) + 1);
                    cur = RS16(f + 6);
                    if (!(cur < RS16(f))) { W16(f + 6, 0); cur = RS16(f + 6); }
                } else {
                    W16(f + 6, RS16(f + 6) - 1);
                    cur = RS16(f + 6);
                    if (cur < 0) { W16(f + 6, RS16(f) - 1); cur = RS16(f + 6); }
                }
                u32 frames = R32(f + 0x10);
                u32 txhd = R32(frames + (u32)(RS16(f + 2) * 12) + 4);
                u32 img = R32(frames + (u32)(cur * 12) + 8);
                if (R32(txhd + 0x1C) & 0x08000000u) W32(txhd + 0x18, img);
                else tex_dl_set_image(R32(txhd + 0x18), img);
            }
        }
        s16 nxt = RS16(f + 0x14);
        f += 0x14;
        if (nxt == 0) break;
    }
}

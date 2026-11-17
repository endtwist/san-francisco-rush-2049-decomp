/* game/frontend/fe10_menudraw.c — front-end overlay (image A) UI draw
 * callbacks of the CHEATS, SELECT MODE and players screens and the players
 * screen's panel statics, hand-ported 1:1 from the ROM disassembly
 * (tools/playable/mdis.py ADDR fn --dump game/frontend/fixtures/players.bin.gz),
 * lane fedraw (docs/076 sec. 11). Every ROM store and call is kept, in ROM
 * order; every value (tables, strings, float constants of the overlay's
 * .rodata) is read from the mirror; only code immediates are literals.
 * Registered for image A (origin 'A') by game/frontend/fe10_adapters.c.
 *
 * Text primitives (all main image): 0x800B65B4 (f12) begin / end text layer,
 * 0x800B42F0 colour, 0x800B74A0 style, 0x800B669C (a0, a1) mode, 0x800B71A0
 * (str, x) / 0x800B7170 (str, x) aligned x, 0x800B71D4 (x, y, str) print,
 * 0x800B3F50 () line height, 0x800B3F00 () glyph height, 0x800B3FA4 (str, -1)
 * width, 0x800B4360 sprintf, 0x800BE9A0 (x, y, w, str) clipped print,
 * 0x800BE078 7-word box print, 0x800BDEBC (w, str) line count, 0x800B39BC
 * (box, x0, y0, x1, y1) frame, 0x800ED66C (f12) / 0x800F6928 (f12) alpha /
 * depth, 0x800ED764 clip mode, 0x800BEA3C (pair by value: the ROM also stores
 * it into its own outgoing slots sp+0 / sp+4) shadow, 0x800A6244 (p, vec,
 * viewport, 0, out) screen position. Text table T = *(0x8017A4E4); the
 * language tables *(0x8017A4EC) / *(0x8017A4F0) / *(0x8017A4FC..).
 *
 * 0x803A5358 CHEATS draw (frame 0x88): title *(T+0xD8) centred at 0x97, y =
 *   (0x12 - glyph height) / 2 + 6; 13 rows of the 21 items around the cursor
 *   s32 0x803B3094 (item = row + cursor - 6, wrapped into 0..20), y from 0x2F
 *   by line height: name = strings[id] (id = s16 (*(0x8017A4FC))[ *(0x8017A4F8)
 *   [0] + item ]), value = strings[id + value + 1] (value s16 0x801164A4[item]),
 *   item 18 instead the number sprintf'd from s8 0x801613AB ("%d" 0x803B8668);
 *   colour 0xB/0xC (cursor), style 0x16/1, value colour/style by the unlock
 *   byte 0x8011648C[item]; the cursor row one pixel up. Returns 1.
 * 0x803A6B50 SELECT MODE draw (frame 0x90): title *(T+0xA0) at (0xA0, 0xA) or
 *   the 3-D anchor 0x803B4624 when s32 0x803B4634 == 1; the players line
 *   sprintf'd (0x803B8854 / 0x803B885C); the 7 mode rows enabled by 0x80399394
 *   (strings *(0x8017A4F0)[*(0x8017A4EC)+0x2C][row]), the cursor row
 *   0x803B469C in style 0x16; 3-D rows: skipped while their f32 +8 is inside
 *   (0x803B9820, 0x803B9824), alpha 128 inside (0x803B9828, 0x803B982C) else
 *   -1, shadow + style 1 below 0x803B9830, position from the row's +0x30
 *   anchor - 0x2D. Returns 1.
 * 0x803A9EEC players-screen draw (frame 0x118): per player p < s16 0x8014A108
 *   by its panel kind s32 0x803BACE0[p] (jump table 0x803B9890): 0 the panel
 *   0x803A7B58 (s2 = p), 1 the wait panel 0x803A87D4 (s3 = p), 2 an empty
 *   frame 0x800B39BC (*(0x803BAC08)[p], -20, 0, -10, 10), 3 the name entry
 *   0x803A8B74 (p in the caller's sp+0 word), 4 0x803A9088 (s2 = p), 5 / 6
 *   the "PLAYER n" header + line (sprintf 0x803B89AC / 0x803B89C0, strings
 *   0x803B89B4 / 0x803B89C8) at the panel record 0x803B5D50 + players * 0x60
 *   + p * 0x18 (-0x5C x, -0x50 y); others nothing. Returns 1.
 * The statics (no own register saves: the caller saves s0..s7, fp, f20..f30;
 * implicit inputs as noted) draw one player's panel: the per-player block
 * B = 0x803B470C + p * 0x580 (+0x430 / +0x3F0 / +0x3B0 anchors, +0x438 depth,
 * +0x388 f32 / +0x3BC u8 footer alpha, 14 rows of 0x40 bytes: +0 kind, +8 f32
 * fade, +0x30 anchor, +0x38 depth, +0x3C u8 alpha) and viewport
 * 0x80150B70 + p * 0x98; scale f22 = *(0x803B5D10) (x 0.5 with >= 2 players),
 * divisor *(0x803B5D24), 300.0.
 *
 * fe10-mutate targets: md_cheats,md_mode,md_players,md_panel,md_wait,md_name,md_9088 ; funcs: shadow,fe_md_cheats_draw,fe_md_mode_draw,fe_md_players_draw,trunc_off,car_search,fe_md_panel,fe_md_wait,fe_md_name,fe_md_9088 */
#include "runtime/pp_rt.h"
#include <string.h>

#define CI(addr, sig, lbl, n, ...) pp_call_i(addr, sig, lbl, n, ##__VA_ARGS__)
#define CV(addr, sig, lbl, n, ...) pp_call_v(addr, sig, lbl, n, ##__VA_ARGS__)
#define A pp_ai
#define S16(v) ((u32)(s32)(s16)(v))

#define TB      0x8017A4E0u       /* text tables: +4 T, +0xC / +0x10 language string lists, +0x1C.. */
#define NPL     0x8014A108u       /* s16 players */
#define BLK(p)  (0x803B470Cu + (u32)(p) * 0x580u)
#define VP(p)   (0x80150B70u + (u32)(p) * 0x98u)
#define REC(n, p) (0x803B5D50u + (u32)(n) * 0x60u + (u32)(p) * 0x18u)

#define COL(c)   CV(0x800B42F0u, "i", "font_size_set", 1, A(c))
#define STY(s)   CV(0x800B74A0u, "i", "text_color_set", 1, A(s))
#define MODE(a, b) CV(0x800B669Cu, "ii", "text_mode_set", 2, A(a), A(b))
#define LINEH()  ((s32)CI(0x800B3F50u, "", "text_line_height", 0))
#define PRINT(x, y, s) CV(0x800B71D4u, "iii", "text_draw", 3, A(S16(x)), A(S16(y)), A(s))
#define ALIGN(s, x) ((s16)CI(0x800B71A0u, "ii", "text_align", 2, A(s), A(S16(x))))
#define DEPTH(f) CV(0x800F6928u, "f", "screen_dim_curve_set", 1, pp_af(f))
#define ALPHA(f) CV(0x800ED66Cu, "f", "screen_fade_set", 1, pp_af(f))
#define POS(p, v, vp, out) CV(0x800A6244u, "iiiii", "title_pos_calc", 5, A(p), A(v), A(vp), A(0), A(out))

/* the text shadow pair *(0x801146BC) / *(0x801146C0), by value (also into the
 * ROM's own outgoing words sp+0 / sp+4) */
static void shadow(u32 fp)
{
    u32 a0 = pp_ld_u32(0x801146BCu), a1 = pp_ld_u32(0x801146C0u);
    pp_st_u32(fp + 0, a0);
    pp_st_u32(fp + 4, a1);
    CV(0x800BEA3Cu, "ii", "text_shadow_set", 2, A(a0), A(a1));
}

/* ---- 0x803A5358 CHEATS draw ------------------------------------------------ */
s32 fe_md_cheats_draw(u32 a0)
{
    PP_FRAME_ROM(fp, 0x88);
    pp_st_u32(fp + 0x88, a0);
    CV(0x800B65B4u, "f", "text_depth_set", 1, pp_af(0.0f));
    COL(0xA);
    STY(0xC);
    s32 x = ALIGN(pp_ld_u32(pp_ld_u32(TB + 4) + 0xD8), 0x97);
    s32 gh = (s32)CI(0x800B3F00u, "", "text_glyph_height", 0);
    s32 h = 0x12 - gh;
    u32 t = pp_ld_u32(TB + 4);
    PRINT(x, h / 2 + 6, pp_ld_u32(t + 0xD8));
    COL(0xC);
    s32 y = 0x2F;
    for (s32 row = 0; row != 13; row++) {
        s32 cur = pp_ld_s32(0x803B3094u);
        u32 val = fp + 0x70, strs, id;
        s32 it = row + cur - 6;
        if (it < 0) it += 0x15;
        else if (it >= 0x15) it -= 0x15;
        if (it == 0x12) {
            CV(0x800B4360u, "iii", "text_sprintf", 3, A(fp + 0x70), A(0x803B8668u), A((u32)(s32)pp_ld_s8(0x801613ABu)));
            u32 lt = pp_ld_u32(TB + 0x1C), ls = pp_ld_u32(TB + 0x20);
            id = pp_ld_u16(ls + 2 * (u32)pp_ld_u16(lt) + 2 * (u32)it);
            cur = pp_ld_s32(0x803B3094u);
            strs = pp_ld_u32(TB + 0x24);
        } else {
            u32 lt = pp_ld_u32(TB + 0x1C), ls = pp_ld_u32(TB + 0x20);
            s32 v = pp_ld_s16(0x801164A4u + 2 * (u32)it);
            strs = pp_ld_u32(TB + 0x24);
            id = pp_ld_u16(ls + 2 * (u32)pp_ld_u16(lt) + 2 * (u32)it);
            val = pp_ld_u32(strs + (u32)v * 4 + id * 4 + 4);
        }
        u32 name = pp_ld_u32(strs + id * 4);
        COL(it == cur ? 0xB : 0xC);
        STY(it == pp_ld_s32(0x803B3094u) ? 0x16 : 1);
        s32 nx = (s16)CI(0x800B7170u, "ii", "text_align_r", 2, A(name), A(0x96));
        s32 up = it == pp_ld_s32(0x803B3094u) ? 1 : 0;
        PRINT(nx, y - up, name);
        u32 fl = 0x8011648Cu + (u32)it;
        s32 c = 0xC;
        if (pp_ld_s8(fl) != 0 && it == pp_ld_s32(0x803B3094u)) c = 0xB;
        COL(c);
        s32 st = 4;
        if (pp_ld_s8(fl) != 0) st = it == pp_ld_s32(0x803B3094u) ? 0xB : 1;
        STY(st);
        up = 0;
        if (pp_ld_s8(fl) != 0 && it == pp_ld_s32(0x803B3094u)) up = 1;
        PRINT(0xA6, y - up, val);
        y += LINEH();
    }
    CV(0x800B65B4u, "f", "text_depth_set", 1, pp_af(-1.0f));
    return 1;
}

/* ---- 0x803A6B50 SELECT MODE draw ------------------------------------------ */
s32 fe_md_mode_draw(u32 a0)
{
    PP_FRAME_ROM(fp, 0x90);
    pp_st_u32(fp + 0x90, a0);
    CV(0x800B65B4u, "f", "text_depth_set", 1, pp_af(0.0f));
    COL(0xD);
    STY(1);
    s32 x = 0xA0, y = 0xA;
    if (pp_ld_s32(0x803B4634u) == 1) {
        MODE(0, 1);
        pp_st_u32(fp + 0x10, fp + 0x58);
        POS(0, 0x803B4624u, 0x80150B70u, fp + 0x58);
        x = pp_ld_s16(fp + 0x58);
        y = pp_ld_s16(fp + 0x5A);
    }
    u32 title = pp_ld_u32(pp_ld_u32(TB + 4) + 0xA0);
    s32 tx = ALIGN(title, x);
    PRINT(tx, y, title);
    y = (s16)(y + 2 * LINEH());
    s32 np = pp_ld_s16(NPL);
    if (np == 1) {
        u32 t = pp_ld_u32(TB + 4);
        CV(0x800B4360u, "iiii", "text_sprintf", 4, A(fp + 0x5C), A(0x803B8854u), A((u32)np), A(pp_ld_u32(t + 0x74)));
    } else {
        u32 lt = pp_ld_u32(TB + 0xC), ls = pp_ld_u32(TB + 0x10);
        CV(0x800B4360u, "iiii", "text_sprintf", 4, A(fp + 0x5C), A(0x803B885Cu), A((u32)np),
           A(pp_ld_u32(ls + 4 * (u32)pp_ld_u16(lt + 0x28))));
    }
    STY(0xA);
    y = (s16)(y + 2 * LINEH());
    COL(0xA);
    for (s32 row = 0; row != 7; row++) {
        if (CI(0x80399394u, "i", "fe_mode_enabled", 1, A((u32)row)) == 0) continue;
        STY(row == pp_ld_s32(0x803B469Cu) ? 0x16 : 1);
        if (pp_ld_s32(0x803B4634u) == 1) {
            u32 r = 0x803B42F4u + (u32)row * 0x40;
            f32 f0 = pp_ld_f32(r + 8);
            if (pp_ld_f32(0x803B9820u) < f0) {
                if (f0 < pp_ld_f32(0x803B9824u)) continue;
            }
            u32 anchor = r + 0x30;
            if (pp_ld_f32(0x803B9828u) < f0 && f0 < pp_ld_f32(0x803B982Cu)) ALPHA(128.0f);
            else ALPHA(-1.0f);
            if (pp_ld_f32(r + 8) < pp_ld_f32(0x803B9830u)) { shadow(fp); STY(1); }
            else { shadow(fp); STY(0x16); }
            pp_st_u32(fp + 0x10, fp + 0x58);
            POS(0, anchor, 0x80150B70u, fp + 0x58);
            x = (s16)(pp_ld_s16(fp + 0x58) - 0x2D);
            y = pp_ld_s16(fp + 0x5A);
        }
        u32 lt = pp_ld_u32(TB + 0xC), ls = pp_ld_u32(TB + 0x10);
        PRINT(x, y, pp_ld_u32(ls + 4 * (u32)pp_ld_u16(lt + 0x2C) + 4 * (u32)row));
        y = (s16)(y + LINEH());
    }
    MODE(0, 3);
    ALPHA(-1.0f);
    shadow(fp);
    CV(0x800B65B4u, "f", "text_depth_set", 1, pp_af(-1.0f));
    return 1;
}

/* trunc((f32)x - ((k * f22) * f24) / *(0x803B5D24)) */
static s32 trunc_off(s32 x, f32 k, f32 f22, f32 f24)
{
    f32 a = k * f22;
    f32 b = a * f24;
    f32 q = b / pp_ld_f32(0x803B5D24u);
    return pp_f2i_s32((f32)x - q);
}

/* the car-object search of rows 3..10 (0x803A82C4 / 0x803A9B9C): first the
 * list *(head) (binary tree: right child +4 when row < sel, else left +0),
 * nodes whose model byte (+8 -> +0 -> +0x10) equals the player's car s8 *name;
 * the k-th match (k = |row - sel|) wins; then the global lists 0x8012E6E0
 * (sel < row or class s8 *cls < 8) / 0x8012E6E4 with the distance
 * row - (3 or 10) and the counter continued (and bumped on every compare) */
static u32 car_search(u32 head, s32 row, s32 sel, u32 name, u32 cls)
{
    u32 s0 = pp_ld_u32(head), v1;
    s32 a2 = 0;
    if (s0 != 0) {
        v1 = pp_ld_u32(s0);
        for (;;) {
            s32 lt = row < sel;
            u32 v0 = pp_ld_u32(v1 + 8);
            if (v0 != 0) {
                u32 m = pp_ld_u32(v0);
                s32 nb = pp_ld_s8(name);
                if (pp_ld_u8(m + 0x10) == nb) {
                    s32 d = row - sel;
                    if (d < 0) d = -d;
                    if (d == a2) break;
                    a2++;
                }
            }
            s0 = lt ? pp_ld_u32(v1 + 4) : pp_ld_u32(v1);
            if (s0 == 0) break;
            v1 = pp_ld_u32(s0);
        }
    }
    if (s0 != 0) return s0;
    if (sel < row || pp_ld_s8(cls) < 8) s0 = pp_ld_u32(0x8012E6E0u);
    else s0 = pp_ld_u32(0x8012E6E4u);
    if (s0 == 0) return 0;
    v1 = pp_ld_u32(s0);
    for (;;) {
        u32 v0 = pp_ld_u32(v1 + 8);
        if (v0 != 0) {
            u32 m = pp_ld_u32(v0);
            s32 nb = pp_ld_s8(name);
            if (pp_ld_u8(m + 0x10) == nb) {
                s32 b = sel < row || pp_ld_s8(cls) < 8 ? 3 : 0xA;
                s32 d;
                if (row - b >= 0) d = row - (sel < row || pp_ld_s8(cls) < 8 ? 3 : 0xA);
                else d = -(row - (sel < row || pp_ld_s8(cls) < 8 ? 3 : 0xA));
                s32 hit = d == a2;
                a2++;
                if (hit) break;
            }
        }
        if (sel < row || pp_ld_s8(cls) < 8) s0 = pp_ld_u32(v1);
        else s0 = pp_ld_u32(v1 + 4);
        if (s0 == 0) break;
        v1 = pp_ld_u32(s0);
    }
    return s0;
}

/* ---- 0x803A7B58 the player panel (s2 = p; frame 0xB0) ---------------------- */
void fe_md_panel(s32 p)
{
    PP_FRAME_ROM(fp, 0xB0);
    f32 f22 = pp_ld_f32(0x803B5D10u);
    if (!(pp_ld_s16(NPL) < 2)) f22 = f22 * 0.5f;
    u32 off = (u32)p << 2;
    pp_st_u32(fp + 0x10, 0xA);
    CV(0x800B39BCu, "iiiii", "ui_box_move", 5, A(pp_ld_u32(0x803BAC08u + off)), A((u32)-0x14), A(0), A((u32)-0xA), A(0xA));
    s32 n = pp_ld_s16(NPL);
    if (n == 1) COL(0xD);
    else if (n == 2) COL(0xB);
    else COL(0xC);
    u32 buf = fp + 0x78;
    CV(0x800B4360u, "iiii", "text_sprintf", 4, A(buf), A(0x803B899Cu), A(pp_ld_u32(pp_ld_u32(TB + 4) + 0x74)), A((u32)(p + 1)));
    STY(pp_ld_u32(0x801146ACu + off));
    MODE(0, 1);
    u32 blk = BLK(p), vp = VP(p);
    pp_st_u32(fp + 0x10, fp + 0x70);
    POS((u32)p, blk + 0x430, vp, fp + 0x70);
    s32 xa4 = pp_ld_s16(fp + 0x70), ya8 = pp_ld_s16(fp + 0x72), xac = 0;
    DEPTH(pp_ld_f32(blk + 0x438) - 10.0f);
    STY(1);
    s32 w = ALIGN(buf, xa4);
    PRINT(w, ya8, buf);
    COL(0xC);
    u32 kp = 0x803BAD80u + off;
    u32 s3 = 0;
    if (pp_ld_u32(kp) == 0) {
        f32 z = pp_ld_f32(blk + 0x38);
        pp_st_f32(fp + 0x64, z);
        pp_st_f32(fp + 0x5C, 0.0f);
        if (pp_ld_s16(NPL) == 1) pp_st_f32(fp + 0x60, 130.0f);
        else pp_st_f32(fp + 0x60, 115.0f);
        pp_st_u32(fp + 0x10, fp + 0x70);
        POS((u32)p, fp + 0x5C, vp, fp + 0x70);
        xa4 = pp_ld_s16(fp + 0x70);
        ya8 = pp_ld_s16(fp + 0x72);
        DEPTH(pp_ld_f32(fp + 0x64) - 10.0f);
        STY(1);
        u32 t = pp_ld_u32(TB + 4);
        s3 = pp_ld_u32(t + 0x17C);
        STY(0x16);
        w = ALIGN(s3, xa4);
        PRINT(w, ya8, s3);
    }
    (void)LINEH();
    if (pp_ld_s16(NPL) == 1) COL(0xA);
    else COL(0xC);
    f32 f30 = pp_ld_f32(0x803B9848u), f28 = pp_ld_f32(0x803B984Cu), f26 = pp_ld_f32(0x803B9850u), f24 = 300.0f;
    u32 cls = 0x803BADC0u + (u32)p, name = 0x803BADBCu + (u32)p;
    u32 v1 = blk;
    for (s32 row = 0; row != 14; row++, v1 += 0x40) {
        f32 f0 = pp_ld_f32(v1 + 8);
        if (f26 < f0) {
            if (f0 < f28) continue;
        }
        u32 al = pp_ld_u8(v1 + 0x3C);
        if (al == 0) continue;
        u32 anchor = v1 + 0x30;
        ALPHA((f32)(s32)al);
        if (pp_ld_f32(v1 + 8) < f30) { shadow(fp); STY(1); }
        else { shadow(fp); STY(0x16); }
        DEPTH(pp_ld_f32(v1 + 0x38) - 10.0f);
        pp_st_u32(fp + 0x10, fp + 0x70);
        POS((u32)p, anchor, vp, fp + 0x70);
        u32 k = pp_ld_u32(v1);
        if (k == 9) xac = pp_ld_s16(fp + 0x70);
        else if (k == 7) xac = trunc_off(pp_ld_s16(fp + 0x70), 65.0f, f22, f24);
        else xac = trunc_off(pp_ld_s16(fp + 0x70), 45.0f, f22, f24);
        ya8 = pp_ld_s16(fp + 0x72);
        if (row == 1) {
            f32 a = 25.0f * f22;
            f32 f20 = a * f24;
            pp_st_u32(fp + 0x10, fp + 0x70);
            POS((u32)p, blk + 0x3F0, vp, fp + 0x70);
            f32 q = f20 / pp_ld_f32(0x803B5D24u);
            xa4 = pp_f2i_s32((f32)pp_ld_s16(fp + 0x70) - q);
        }
        u32 lt = pp_ld_u32(TB + 0xC), ls = pp_ld_u32(TB + 0x10);
        u32 base = ls + 4 * (u32)pp_ld_u16(lt + 0x2A);
        if (row < 4) s3 = pp_ld_u32(base + 4 * (u32)row);
        else if (row < 0xB) s3 = pp_ld_u32(base + 0xC);
        else s3 = pp_ld_u32(base + 4 * (u32)row - 0x1C);
        if (row == 0) {
            if (row == pp_ld_s32(kp)) STY(pp_ld_s8(0x803BADB8u + (u32)p) != 0 ? 1 : 0x16);
            else STY(1);
            PRINT(xac, ya8, s3);
        } else if (row == 1) {
            s32 s6 = (s16)xa4;
            STY(pp_ld_s32(kp) == 1 ? 0x16 : 1);
            s32 y = (s16)ya8;
            PRINT(xac, y, s3);
            s3 = pp_ld_u32(0x8011EAD0u + 4 * (u32)(s32)pp_ld_s8(name));
            PRINT(s6, y, s3);
        } else if (row == 2) {
            s32 b = pp_ld_s8(cls);
            u32 t = pp_ld_u32(TB + 4);
            switch ((u32)(b + 5) < 6 ? b + 5 : -1) {   /* jump table 0x803B9854 */
            case 0: s3 = pp_ld_u32(t + 0x284); break;
            case 1: s3 = pp_ld_u32(t + 0x294); break;
            case 2: s3 = pp_ld_u32(t + 0x2A4); break;
            case 3: s3 = pp_ld_u32(t + 0x298); break;
            case 4: s3 = pp_ld_u32(t + 0x2A0); break;
            case 5: s3 = pp_ld_u32(t + 0x250); break;
            default: break;
            }
            if (pp_ld_u32(0x803BAC68u + 4 * (u32)(s32)pp_ld_s8(name)) != 0) s3 = pp_ld_u32(pp_ld_u32(TB + 4) + 0x284);
            STY(0);
            w = ALIGN(s3, xac);
            PRINT(w, ya8, s3);
        } else if (row < 0xB) {
            u32 head = 0x803BAC80u + off;
            u32 s0 = car_search(head, row, pp_ld_s32(kp), name, cls);
            if (s0 != 0) {
                s32 np = pp_ld_s16(NPL);
                u32 str = pp_ld_u32(s0) + 0x14;
                s32 wd;
                if (np == 1) wd = 0x62;
                else wd = (s16)(np == 2 ? 0x46 : 0x37);
                u32 r = CI(0x800B3FA4u, "ii", "text_width", 2, A(str), A(0xFFFFFFFFu));
                if ((u32)wd < r) CV(0x800ED764u, "i", "mode_byte_set", 1, A(0));
                if (row == pp_ld_s32(kp) && s0 == pp_ld_u32(head)) {
                    STY(pp_ld_s8(0x803BADB8u + (u32)p) != 0 ? 1 : 0x16);
                } else {
                    STY(1);
                    if (CI(0x80395E24u, "iii", "fe_players_car_taken", 3, A(s0), A(0), A((u32)p)) != 0) STY(0);
                }
                CV(0x800BE9A0u, "iiii", "text_clip", 4, A(S16(xac)), A(S16(ya8)), A(S16(wd)), A(str));
                CV(0x800ED764u, "i", "mode_byte_set", 1, A(0xFFFFFFFFu));
            }
        } else {
            STY(row == pp_ld_s32(kp) ? 0x16 : 1);
            if (row == 0xB) {
                if (CI(0x80396F44u, "ii", "fe_players_other_in_name", 2, A(0), A((u32)p)) != 0) STY(0);
            } else if (row == 0xC) {
                if (CI(0x80396EE8u, "ii", "fe_players_other_in_car", 2, A(0), A((u32)p)) != 0) STY(0);
            }
            PRINT(xac, ya8, s3);
        }
        (void)LINEH();
    }
    s32 a1 = pp_ld_s32(kp);
    if (a1 == 0 || (a1 >= 3 && a1 < 0xB)) {
        f32 a = 45.0f * f22;
        f32 f20 = a * 300.0f;
        u32 sel = 0x803BADB8u + (u32)p;
        pp_st_u32(fp + 0x10, fp + 0x70);
        POS((u32)p, blk + 0x3B0, vp, fp + 0x70);
        f32 q = f20 / pp_ld_f32(0x803B5D24u);
        ya8 = pp_ld_s16(fp + 0x72);
        xa4 = pp_f2i_s32((f32)pp_ld_s16(fp + 0x70) - q);
        STY(pp_ld_s8(sel) == 1 ? 0x16 : 1);
        f32 f0 = pp_ld_f32(blk + 0x388);
        int draw;
        if (f0 <= f26) draw = 1;
        else draw = f28 <= f0;
        if (draw) {
            u32 al = pp_ld_u8(blk + 0x3BC);
            if (al != 0) {
                ALPHA((f32)(s32)al);
                if (pp_ld_f32(blk + 0x388) < f30) { shadow(fp); STY(1); }
                else { shadow(fp); STY(0x16); }
                u32 t = pp_ld_u32(TB + 4);
                PRINT(xa4, ya8, pp_ld_u32(t + 0xCC));
            }
        }
    }
    MODE(0, 3);
    ALPHA(-1.0f);
    CV(0x800B65B4u, "f", "text_depth_set", 1, pp_af(0.0f));
}

/* ---- 0x803A87D4 the wait panel (s3 = p; frame 0x58) ------------------------ */
void fe_md_wait(s32 p)
{
    PP_FRAME_ROM(fp, 0x58);
    COL(pp_ld_s16(NPL) < 2 ? 0xD : 0xB);
    u32 car = pp_ld_u32(0x8014A160u + (u32)p * 0x4C);
    u32 off = (u32)p << 2, s1;
    if (car != 0) s1 = pp_ld_u32(car) + 0x14;
    else s1 = pp_ld_u32(0x80146150u + off) + 0x14;
    STY(pp_ld_u32(0x801146ACu + off));
    MODE(1, 1);
    u32 blk = BLK(p);
    pp_st_u32(fp + 0x10, fp + 0x48);
    POS((u32)p, blk + 0x430, VP(p), fp + 0x48);
    f32 d = pp_ld_f32(blk + 0x438) - 10.0f;
    s32 x = pp_ld_s16(fp + 0x48), y = pp_ld_s16(fp + 0x4A);
    DEPTH(d);
    STY(1);
    s32 x16 = (s16)x;
    CV(0x800BE9A0u, "iiii", "text_clip", 4, A(S16(x16)), A(S16(y)), A(0x45), A(s1));
    y = y + 2 * LINEH();
    s32 y0 = (s16)(y - 4);
    MODE(0, 3);
    DEPTH(0.0f);
    s1 = pp_ld_u32(pp_ld_u32(TB + 4) + 0x25C);
    STY(1);
    s32 w = ALIGN(s1, x16);
    PRINT(w, y, s1);
    s32 wd = (s16)CI(0x800B3FA4u, "ii", "text_width", 2, A(s1), A(0xFFFFFFFFu));
    y = y + LINEH();
    s32 n = pp_ld_s16(NPL), cnt = 0, other = 0;
    for (s32 i = 0; i < n; i++) {
        if (i == p) continue;
        if (pp_ld_u32(0x803BACE0u + 4 * (u32)i) == 1) continue;
        other = i;
        pp_st_u32(fp + 0x3C, (u32)i);
        cnt++;
    }
    if (cnt == 1) {
        u32 o4 = (u32)other << 2;
        STY(pp_ld_u32(0x801146ACu + o4));
        u32 oc = pp_ld_u32(0x8014A160u + (u32)pp_ld_s32(fp + 0x3C) * 0x4C);
        if (oc == 0) s1 = pp_ld_u32(0x80146150u + o4) + 0x14;
        else s1 = pp_ld_u32(oc) + 0x14;
    } else {
        s1 = pp_ld_u32(pp_ld_u32(TB + 4) + 0x7C);
    }
    w = ALIGN(s1, x16);
    PRINT(w, y, s1);
    u32 r = CI(0x800B3FA4u, "ii", "text_width", 2, A(s1), A(0xFFFFFFFFu));
    if ((u32)wd < r) wd = (s16)CI(0x800B3FA4u, "ii", "text_width", 2, A(s1), A(0xFFFFFFFFu));
    s32 cx = pp_ld_s32(REC(pp_ld_s16(NPL), p) - 0x50);
    s32 lh = LINEH();
    s32 h = wd / 2;
    pp_st_u32(fp + 0x10, (u32)(2 * lh + y0 + 8));
    CV(0x800B39BCu, "iiiii", "ui_box_move", 5, A(pp_ld_u32(0x803BAC08u + off)), A((u32)(cx - h - 4)), A((u32)y0),
       A((u32)(cx + h + 4)), A((u32)(2 * lh + y0 + 8)));
}

/* ---- 0x803A8B74 the name entry (p = the caller's word sp+0; frame 0x58) ---- */
void fe_md_name(void)
{
    PP_FRAME_ROM(fp, 0x58);
    COL(pp_ld_s16(NPL) < 2 ? 0xD : 0xB);
    MODE(1, 1);
    s32 p = pp_ld_s32(fp + 0x58);
    u32 blk = BLK(p);
    pp_st_u32(fp + 0x10, fp + 0x3C);
    POS((u32)p, blk + 0x430, VP(p), fp + 0x3C);
    f32 d = pp_ld_f32(blk + 0x438) - 10.0f;
    s32 x = pp_ld_s16(fp + 0x3C), y = pp_ld_s16(fp + 0x3E);
    DEPTH(d);
    STY(0x16);
    s32 wd = pp_ld_s16(NPL) == 1 ? 0x96 : 0x45;
    p = pp_ld_s32(fp + 0x58);
    CV(0x800BE9A0u, "iiii", "text_clip", 4, A(S16(x)), A(S16(y)), A(S16(wd)), A(0x803BAC98u + (u32)p * 0xD));
    MODE(0, 1);
    COL(0xB);
    DEPTH(0.0f);
    MODE(0, 3);
    p = pp_ld_s32(fp + 0x58);
    s32 n = pp_ld_s16(NPL);
    u32 pr = (u32)p * 0x18;
    u32 rec = 0x803B5D50u + (u32)n * 0x60 + pr;
    s32 ry = pp_ld_s32(rec - 0x5C);
    pp_st_u8(fp + 0x51, 0);
    s32 rx = pp_ld_s32(rec - 0x50);
    pp_st_u32(fp + 0x2C, pr);
    ry += 0x20;
    if (!(n < 2)) ry -= 0x1A;
    if (n == 1) {
        pp_st_s16(fp + 0x3A, (s16)(ry - 4));
        STY(1);
        u32 t = pp_ld_u32(TB + 4);
        s32 w = ALIGN(pp_ld_u32(t + 0x258), rx);
        t = pp_ld_u32(TB + 4);
        PRINT(w, ry, pp_ld_u32(t + 0x258));
    }
    COL(0xC);
    n = pp_ld_s16(NPL);
    rec = 0x803B5D50u + (u32)n * 0x60 + pr;
    rx = pp_ld_s32(rec - 0x50) - 0x30;
    ry = pp_ld_s32(rec - 0x5C) + 0x2E;
    if (!(n < 2)) {
        ry -= 0x1A;
        pp_st_s16(fp + 0x3A, (s16)(ry - 4));
    }
    p = pp_ld_s32(fp + 0x58);
    s32 y16 = (s16)ry;
    u32 cur = 0x803BACD0u + (u32)p * 2;
    u32 one = fp + 0x50;
    s32 i = 0, nx;
    do {
        u32 chars = pp_ld_u32(0x80117420u);
        s32 c = pp_ld_s16(cur);
        pp_st_u8(fp + 0x50, pp_ld_u8(chars + (u32)i));
        STY(i == c ? 0x16 : 1);
        s32 w = ALIGN(one, rx);
        PRINT(w, y16, one);
        nx = i + 1;
        rx += 0xC;
        if (nx % 9 == 0) {
            s32 m = pp_ld_s16(NPL);
            ry += 0xA;
            rx = pp_ld_s32(0x803B5D00u + (u32)m * 0x60 + pr) - 0x30;
            y16 = (s16)ry;
        }
        i = nx;
    } while (nx != 0x36);
    n = pp_ld_s16(NPL);
    s32 bx = pp_ld_s32(0x803B5D00u + (u32)n * 0x60 + pr);
    rx = bx - 0x24;
    STY(pp_ld_s16(cur) == -3 ? 0x16 : 0x10);
    s32 w = ALIGN(0x803B5EE4u, rx);
    PRINT(w, y16, 0x803B5EE4u);
    rx += 0x24;
    STY(pp_ld_s16(cur) == -2 ? 0x16 : 0x10);
    w = ALIGN(0x803B5EDCu, rx);
    PRINT(w, y16, 0x803B5EDCu);
    rx += 0x24;
    STY(pp_ld_s16(cur) == -1 ? 0x16 : 0x10);
    w = ALIGN(0x803B5EE0u, rx);
    PRINT(w, y16, 0x803B5EE0u);
    p = pp_ld_s32(fp + 0x58);
    n = pp_ld_s16(NPL);
    bx = pp_ld_s32(0x803B5D00u + (u32)n * 0x60 + pr);
    ry += 0xA;
    pp_st_u32(fp + 0x10, (u32)(ry + 4));
    CV(0x800B39BCu, "iiiii", "ui_box_move", 5, A(pp_ld_u32(0x803BAC08u + 4 * (u32)p)), A((u32)(bx - 0x38)),
       A((u32)(s32)pp_ld_s16(fp + 0x3A)), A((u32)(bx + 0x38)), A((u32)(ry + 4)));
}

/* ---- 0x803A9088 the car / ghost panel (s2 = p; frame 0x110) ---------------- */
void fe_md_9088(s32 p)
{
    PP_FRAME_ROM(fp, 0x110);
    s32 n = pp_ld_s16(NPL);
    f32 f22 = pp_ld_f32(0x803B5D10u);
    if (!(n < 2)) f22 = f22 * 0.5f;
    COL(n < 2 ? 0xD : 0xC);
    u32 off = (u32)p << 2;
    u32 s7 = pp_ld_u32(pp_ld_u32(0x8017A4E4u) + 0x230);
    STY(pp_ld_u32(0x801146ACu + off));
    MODE(0, 1);
    u32 blk = BLK(p), vp = VP(p);
    pp_st_u32(fp + 0x10, fp + 0x70);
    POS((u32)p, blk + 0x430, vp, fp + 0x70);
    s32 x104 = pp_ld_s16(fp + 0x70), y108 = pp_ld_s16(fp + 0x72);
    DEPTH(pp_ld_f32(blk + 0x438) - 10.0f);
    STY(1);
    s32 x38 = (s16)x104;
    s32 w = ALIGN(s7, x38);
    PRINT(w, y108, s7);
    y108 = y108 + LINEH();
    COL(pp_ld_s16(NPL) < 2 ? 0xA : 0xC);
    u32 rp = (u32)p * 0x18;
    if (pp_ld_s8(0x803BADCCu + (u32)p) == 1 || pp_ld_s8(0x803BADD4u + (u32)p) == 1) {
        int ghost = pp_ld_s8(0x803BADCCu + (u32)p) == 1;
        MODE(0, 3);
        DEPTH(0.0f);
        y108 = y108 + LINEH();
        s32 s5 = (s16)(y108 - 4);
        u32 buf = fp + 0x80;
        u32 t = pp_ld_u32(0x8017A4E4u);
        if (ghost) {
            u32 a4 = pp_ld_u32(t + 0x238);
            pp_st_u32(fp + 0x10, a4);
            CV(0x800B4360u, "iiiii", "text_sprintf", 5, A(buf), A(0x803B89A4u), A(pp_ld_u32(t + 0x234)),
               A(0x803BADD8u + (u32)p * 0xD), A(a4));
        } else {
            CV(0x800B4360u, "iii", "text_sprintf", 3, A(buf), A(pp_ld_u32(t + 0x244)), A(0x803BADD8u + (u32)p * 0xD));
        }
        STY(1);
        MODE(1, 3);
        u32 rec = 0x803B5D50u + (u32)pp_ld_s16(NPL) * 0x60 + rp;
        s32 bh = (s16)(pp_ld_s32(rec - 0x54) + pp_ld_s32(rec - 0x5C) - y108);
        pp_st_s32(fp + 0x10, -1);
        pp_st_u32(fp + 0x14, 0);
        pp_st_u32(fp + 0x18, buf);
        CV(0x800BE078u, "iiiiiii", "camera_auto_follow", 7, A(S16(x38)), A(S16(y108)),
           A((u32)(s32)pp_ld_s16(rec - 0x56)), A((u32)bh), A(0xFFFFFFFFu), A(0), A(buf));
        MODE(0, 3);
        rec = 0x803B5D50u + (u32)pp_ld_s16(NPL) * 0x60 + rp;
        s32 lines = (s16)CI(0x800BDEBCu, "ii", "text_lines", 2, A((u32)(s32)pp_ld_s16(rec - 0x56)), A(buf));
        s32 lh = LINEH();
        if (ghost) {
            y108 = y108 + (s32)((u32)lh * (u32)(lines + 1));
            u32 lt = pp_ld_u32(TB + 0xC), ls = pp_ld_u32(TB + 0x10);
            u32 sel = 0x803BADD0u + (u32)p;
            s7 = pp_ld_u32(ls + 4 * (u32)pp_ld_u16(lt + 0x30));
            STY(pp_ld_s8(sel) == 1 ? 0x16 : 1);
            s32 lx = (s16)CI(0x800B7170u, "ii", "text_align_r", 2, A(s7), A(S16(x104 - 5)));
            s32 yy = (s16)y108;
            PRINT(lx, yy, s7);
            lt = pp_ld_u32(TB + 0xC); ls = pp_ld_u32(TB + 0x10);
            s7 = pp_ld_u32(ls + 4 * (u32)pp_ld_u16(lt + 0x30) + 4);
            STY(pp_ld_s8(sel) != 0 ? 1 : 0x16);
            PRINT(x104 + 5, yy, s7);
            y108 = y108 + LINEH();
        } else {
            y108 = y108 + (s32)((u32)lh * (u32)lines);
        }
        s32 v1 = pp_ld_s32(0x803B5D50u + (u32)pp_ld_s16(NPL) * 0x60 + rp - 0x58);
        s32 h = v1 / 2;
        pp_st_u32(fp + 0x10, (u32)(y108 + 4));
        CV(0x800B39BCu, "iiiii", "ui_box_move", 5, A(pp_ld_u32(0x803BAC08u + off)), A((u32)(x104 - h - 4)), A((u32)s5),
           A((u32)(h + x104 + 4)), A((u32)(y108 + 4)));
    } else {
        pp_st_u32(fp + 0x10, 0xA);
        CV(0x800B39BCu, "iiiii", "ui_box_move", 5, A(pp_ld_u32(0x803BAC08u + off)), A((u32)-0x14), A(0), A((u32)-0xA), A(0xA));
        f32 f30 = pp_ld_f32(0x803B986Cu), f28 = pp_ld_f32(0x803B9870u), f26 = pp_ld_f32(0x803B9874u), f24 = 300.0f;
        u32 name = 0x803BADBCu + (u32)p, cls = 0x803BADC0u + (u32)p;
        u32 v1 = blk;
        s32 fpv = 0, x38b = x38;
        for (s32 row = 0; row != 14; row++, v1 += 0x40) {
            f32 f0 = pp_ld_f32(v1 + 8);
            if (f26 < f0) {
                if (f0 < f28) continue;
            }
            u32 al = pp_ld_u8(v1 + 0x3C);
            if (al == 0) continue;
            u32 anchor = v1 + 0x30;
            ALPHA((f32)(s32)al);
            if (pp_ld_f32(v1 + 8) < f30) { shadow(fp); STY(1); }
            else { shadow(fp); STY(0x16); }
            DEPTH(pp_ld_f32(v1 + 0x38) - 10.0f);
            pp_st_u32(fp + 0x10, fp + 0x70);
            POS((u32)p, anchor, vp, fp + 0x70);
            u32 k = pp_ld_u32(v1);
            if (k == 9) fpv = trunc_off(pp_ld_s16(fp + 0x70), 105.0f, f22, f24);
            else if (k == 7) fpv = trunc_off(pp_ld_s16(fp + 0x70), 65.0f, f22, f24);
            else fpv = trunc_off(pp_ld_s16(fp + 0x70), 45.0f, f22, f24);
            y108 = pp_ld_s16(fp + 0x72);
            if (row == 0 || (row >= 3 && row < 0xB)) {
                f32 a = 45.0f * f22;
                f32 f20 = a * f24;
                pp_st_u32(fp + 0x10, fp + 0x70);
                POS((u32)p, blk + 0x3B0, vp, fp + 0x70);
                f32 q = f20 / pp_ld_f32(0x803B5D24u);
                x104 = pp_f2i_s32((f32)pp_ld_s16(fp + 0x70) - q);
            } else if (row == 1) {
                f32 a = 25.0f * f22;
                f32 f20 = a * f24;
                pp_st_u32(fp + 0x10, fp + 0x70);
                POS((u32)p, blk + 0x3F0, vp, fp + 0x70);
                f32 q = f20 / pp_ld_f32(0x803B5D24u);
                x104 = pp_f2i_s32((f32)pp_ld_s16(fp + 0x70) - q);
            }
            if (row == 1) {
                x38b = (s16)x104;
                STY(pp_ld_s8(0x803BADC8u + (u32)p) == 1 ? 0x16 : 1);
                u32 lt = pp_ld_u32(TB + 0xC), ls = pp_ld_u32(TB + 0x10);
                s32 yy = (s16)y108;
                PRINT(fpv, yy, pp_ld_u32(ls + 4 * (u32)pp_ld_u16(lt + 0x2A) + 4 * (u32)row));
                s7 = pp_ld_u32(0x8011EAD0u + 4 * (u32)(s32)pp_ld_s8(name));
                PRINT(x38b, yy, s7);
            } else if (row == 2) {
                s32 b = pp_ld_s8(cls);
                f32 a = 65.0f * f22;
                f32 bb = a * f24;
                f32 f2 = bb / pp_ld_f32(0x803B5D24u);
                u32 t = pp_ld_u32(0x8017A4E4u);
                switch ((u32)(b + 5) < 6 ? b + 5 : -1) {   /* jump table 0x803B9878 */
                case 0: s7 = pp_ld_u32(t + 0x284); break;
                case 1: s7 = pp_ld_u32(t + 0x294); break;
                case 2: s7 = pp_ld_u32(t + 0x2A4); break;
                case 3: s7 = pp_ld_u32(t + 0x298); break;
                case 4: s7 = pp_ld_u32(t + 0x2A0); break;
                case 5: s7 = pp_ld_u32(t + 0x250); break;
                default: break;
                }
                fpv = pp_f2i_s32((f32)fpv + f2);
                STY(0);
                w = ALIGN(s7, fpv);
                PRINT(w, y108, s7);
            } else if (row >= 3 && row < 0xB) {
                u32 head = 0x803BAC80u + off, sel = 0x803BADC8u + (u32)p;
                u32 s0 = car_search(head, row, pp_ld_s8(sel), name, cls);
                if (s0 != 0) {
                    s32 np = pp_ld_s16(NPL);
                    s7 = pp_ld_u32(s0) + 0x14;
                    s32 wd;
                    if (np == 1) wd = 0x62;
                    else wd = (s16)(np == 2 ? 0x46 : 0x37);
                    pp_st_u32(fp + 0x34, head);
                    u32 r = CI(0x800B3FA4u, "ii", "text_width", 2, A(s7), A(0xFFFFFFFFu));
                    if ((u32)wd < r) CV(0x800ED764u, "i", "mode_byte_set", 1, A(0));
                    if (row == pp_ld_s8(sel) && s0 == pp_ld_u32(head)) {
                        STY(0x16);
                    } else {
                        u32 lk = 0x803BAD00u + (u32)p * 0xE + (u32)row;
                        STY(1);
                        if (CI(0x80395E24u, "iii", "fe_players_car_taken", 3, A(s0), A(0), A((u32)p)) != 0) STY(0);
                        if (pp_ld_s8(lk) == 0) STY(4);
                    }
                    CV(0x800BE9A0u, "iiii", "text_clip", 4, A(S16(fpv)), A(S16(y108)), A(S16(wd)), A(s7));
                    CV(0x800ED764u, "i", "mode_byte_set", 1, A(0xFFFFFFFFu));
                }
            }
            (void)LINEH();
        }
    }
    MODE(0, 3);
    ALPHA(-1.0f);
    CV(0x800B65B4u, "f", "text_depth_set", 1, pp_af(0.0f));
}

/* ---- 0x803A9EEC players-screen draw --------------------------------------- */
s32 fe_md_players_draw(u32 a0)
{
    PP_FRAME_ROM(fp, 0x118);
    pp_st_u32(fp + 0x118, a0);
    CV(0x800B65B4u, "f", "text_depth_set", 1, pp_af(0.0f));
    s32 n = pp_ld_s16(NPL);
    s32 p = 0;
    if (n > 0) {
        u32 off = 0, kp = 0x803BACE0u, s0;
        do {
            u32 k = pp_ld_u32(kp);
            s0 = (u32)p + 1;
            switch (k < 7 ? (s32)k : -1) {   /* jump table 0x803B9890 */
            case 0:
                pp_st_u32(fp + 0x114, (u32)p);
                CV(0x803A7B58u, "i", "fe_md_panel", 1, A((u32)p));
                n = pp_ld_s16(NPL);
                break;
            case 1:
                pp_st_u32(fp + 0x114, (u32)p);
                CV(0x803A87D4u, "i", "fe_md_wait", 1, A((u32)p));
                n = pp_ld_s16(NPL);
                break;
            case 2:
                pp_st_u32(fp + 0x10, 0xA);
                CV(0x800B39BCu, "iiiii", "ui_box_move", 5, A(pp_ld_u32(0x803BAC08u + off)), A((u32)-0x14), A(0), A((u32)-0xA), A(0xA));
                n = pp_ld_s16(NPL);
                break;
            case 3:
                pp_st_u32(fp + 0, (u32)p);
                pp_st_u32(fp + 0x114, (u32)p);
                CV(0x803A8B74u, "", "fe_md_name", 0);
                n = pp_ld_s16(NPL);
                break;
            case 4:
                pp_st_u32(fp + 0x114, (u32)p);
                CV(0x803A9088u, "i", "fe_md_9088", 1, A((u32)p));
                n = pp_ld_s16(NPL);
                break;
            case 5: case 6: {
                int six = k == 6;
                u32 rec = REC(n, p);
                s32 y = pp_ld_s32(rec - 0x5C), x = pp_ld_s32(rec - 0x50);
                u32 sty = 0x801146ACu + off;
                if (!(n < 3)) COL(0xB);
                else if (n == 2) COL(0xA);
                else COL(0xD);
                u32 buf = six ? fp + 0x90 : fp + 0xD0;
                CV(0x800B4360u, "iiii", "text_sprintf", 4, A(buf), A(six ? 0x803B89C0u : 0x803B89ACu),
                   A(pp_ld_u32(pp_ld_u32(0x8017A4E4u) + 0x74)), A(s0));
                STY(pp_ld_u32(sty));
                s32 x16 = (s16)x;
                s32 w = ALIGN(buf, x16);
                PRINT(w, y, buf);
                y = y + 2 * LINEH();
                n = pp_ld_s16(NPL);
                if (!(n < 3)) COL(0xC);
                else if (n == 2) COL(0xB);
                else COL(0xA);
                STY(0x11);
                u32 s = six ? 0x803B89C8u : 0x803B89B4u;
                w = ALIGN(s, x16);
                PRINT(w, y, s);
                n = pp_ld_s16(NPL);
                break;
            }
            default:
                break;
            }
            off += 4;
            kp += 4;
            p = (s32)s0;
        } while ((s32)s0 < n);
    }
    CV(0x800B65B4u, "f", "text_depth_set", 1, pp_af(-1.0f));
    return 1;
}

#define RET0 PPRet r; memset(&r, 0, sizeof r)
static PPRet t_cheats(const PPArg *a) { RET0; r.i = (u32)fe_md_cheats_draw(a[0].v.i); return r; }
static PPRet t_mode(const PPArg *a) { RET0; r.i = (u32)fe_md_mode_draw(a[0].v.i); return r; }
static PPRet t_players(const PPArg *a) { RET0; r.i = (u32)fe_md_players_draw(a[0].v.i); return r; }
static PPRet t_panel(const PPArg *a) { RET0; fe_md_panel((s32)a[0].v.i); return r; }
static PPRet t_wait(const PPArg *a) { RET0; fe_md_wait((s32)a[0].v.i); return r; }
static PPRet t_name(const PPArg *a) { RET0; (void)a; fe_md_name(); return r; }
static PPRet t_9088(const PPArg *a) { RET0; fe_md_9088((s32)a[0].v.i); return r; }
static const PPPortInfo e_cheats = { "fe_md_cheats_draw", 0x803A5358u, "i", 'i', 32, t_cheats, 'A' };
static const PPPortInfo e_mode = { "fe_md_mode_draw", 0x803A6B50u, "i", 'i', 32, t_mode, 'A' };
static const PPPortInfo e_players = { "fe_md_players_draw", 0x803A9EECu, "i", 'i', 32, t_players, 'A' };
static const PPPortInfo e_panel = { "fe_md_panel", 0x803A7B58u, "i", 'v', 32, t_panel, 'A' };
static const PPPortInfo e_wait = { "fe_md_wait", 0x803A87D4u, "i", 'v', 32, t_wait, 'A' };
static const PPPortInfo e_name = { "fe_md_name", 0x803A8B74u, "", 'v', 32, t_name, 'A' };
static const PPPortInfo e_9088 = { "fe_md_9088", 0x803A9088u, "i", 'v', 32, t_9088, 'A' };
const PPPortInfo *const fe10_menudraw_entries[] = { &e_cheats, &e_mode, &e_players, &e_panel, &e_wait, &e_name, &e_9088, NULL };

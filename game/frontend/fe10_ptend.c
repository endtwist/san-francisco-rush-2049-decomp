/* game/frontend/fe10_ptend.c — batch 14 "post-race" ports (docs/105): the end-of-race screens a real
 * player reaches that had no C version (playthrough gate, docs/095 sec. 2.3), hand-ported 1:1 from the ROM
 * disassembly (tools/playable/mdis.py ADDR N; dumps/b13a/dis/ADDR.s). Every ROM store and call kept in ROM order,
 * every value read from the mirror (no ROM data compiled in). Registered (origin 'h', main image) through
 * game/frontend/playthru_adapters.c (fe10_ptend_entries). Oracle: game/frontend/test_fe10.sh
 * (targets fe10_t_ptend.inc, cases gen_cases_fe10_ptend.py).
 *
 * Shared helpers (as fe10_ptres.c): lock(font) = osRecvMesg (0x801461D0, 0, 1); 0x800B4200 slot_state_setup
 * (font in s2, its IPA register); osSendMesg (0x801461D0, 0, 0). bgbox = 0x80100D5C (IPA t1 x, t2 w, a2 colour
 * bytes, t3 y, t4 h; the production port's C order (x, w, colour, y, h), tools/port2/world/data/argmaps.txt).
 * 0x800B74A0 text colour, 0x800B71D4 text at (x, y, str), 0x800B3FA4 string width (str, -1), 0x800B4360 sprintf,
 * 0x800BE7BC copy at most n bytes, 0x800B65B4 render_helper (f32).
 *
 * 0x800B438C "voice_stop" (inventory name; really the message box behind "CONTROLLER n ..." / "<player> ..."
 *   messages; frame 0x98, s0..s4 used unsaved, no argument). lock (0xD). Width w of the message:
 *   s8 0x80117350 != 0: sprintf (sp+0x48, 0x801210B0 "CONTROLLER %d %s", s32 0x8015698C + 1,
 *   *(*0x8017A4E4 + 0x3A4)), w = width; else by u32 0x801170FC: 7 / 8: w = width of the string table entry
 *   *(*0x8017A4F0 + 4 u16 *(*0x8017A4EC + 0x70) + 4 state); 6: w = 0; other: sprintf (sp+0x48, 0x801210C4
 *   "%s %s", *(*(0x8014A160 + 0x4C s32 0x8015698C)) + 0x14, *(*0x8017A4F0 + 4 u16 *(*0x8017A4EC + 0x70))),
 *   w = width. The box handle u32 0x8011734C: 0 -> 0x800B3B4C (-0x14, 0, -10, 10, 0xB0, 0, 0, 0) stored there.
 *   w == 0: 0x800B39BC (box, -0x14, 0, -10, 10) (hidden); else with x = s16 0x80117280, y = s16 0x80117282,
 *   h = 0x800B3F50 () (line height): 0x800B39BC (box, x - w/2 - 8, y - 4, w/2 + x + 8, h + y + 4) (w/2 signed).
 *
 * 0x80104704 highscore_name_entry_draw (IPA: player p in s5; frame 0x88; s0..s7, fp used unsaved; the tail
 *   0x80104A58 is the inventory's "highscore_entry_anim", not a function entry: wave2/world STATUS.md). lock
 *   (0xC). Layout record B = 0x801148E8 + 0x30 * s16 0x80151AD0 + 12 p (re-read before each use): y = s16 B-0x2E,
 *   x = s16 B-0x28. Title: colour 1, *(*0x8017A4E4 + 0x258) centred at (x, y + 4). Name so far: colour 0x16,
 *   the string 0x80143A50 + 13 p centred at (x, y + 0xF). The 54 characters of the table *0x80117420 (one-byte
 *   strings at sp+0x84) in rows of 9, 12 apart, the first at x - 0x30, rows 10 apart from y + 0x1E; colour 0x16
 *   for the cursor s16 0x80144010 [p], else 1. Then the three keys at x - 0x24 / x / x + 0x24 on the last row:
 *   0x801149B0 (cursor -3), 0x801149A8 (-2), 0x801149AC (-1), colour 0x16 when the cursor is on it, else 0x10.
 *   Every text is centred: x - (u32)width >> 1, both coordinates truncated to s16.
 *
 * 0x80102448 stunt_results_table_draw (IPA leaf of 0x80102F30, frame 0x178, no argument). rows 13 (s5), columns
 *   c = s16 0x8014A108 + 1 (s4; players + the label column). Pass 1: a box per cell except (0,0):
 *   x = 0xA0 - c*60/2 + s4*60, y = s5*14 + 0x13 (+7 from row 3 on; row 3 col 0 also draws a full-width
 *   separator (x, c*60, y, 7) first), 60 x 14, colour {0,0,0,0xC0} tinted for s4, s5 > 0 by s4 (1 byte 2,
 *   2 byte 0, 3 bytes 1+0, 4 byte 1). render_helper (0), 0x80118E20 = 0x80118E24 = 1, lock (0xB). Pass 2 (cells
 *   except (0,0), each followed by lock (0xB)): row 0: colour s32 0x801146A8 [s4], name **(0x8014A114 + 0x4C s4)
 *   + 0x14 copied (0x3C) to sp+0x70 at (x + 0x1E, y + 7); col 0: lock (0xC), colour 1, label row 1
 *   *(*0x8017A4E4 + 0x208), row 2 *(... + 0x354), rows >= 3 sprintf (sp+0x140, *(*0x8017A4F0 + 4 u16
 *   *(*0x8017A4EC + 0x4A) + 4 s5 - 0xC)); other cells: colour 1, sprintf "%d" of s32 0x80151FD4 [0x78 s4]
 *   (row 1), s32 0x80151FC8 [0x78 s4] (row 2), s16 0x80152002 [0x78 s4 + 2 s5] (rows >= 3); rows > 0 printed
 *   at ((s16)(s4*60 - c*60/2 + 0xBE), (s16)(y + 7)). render_helper (-1), 0x80118E24 = 3, 0x80118E20 = 0.
 *
 * 0x80101904 battle_results_table_draw (IPA, frame 0x168, no argument). rows r = s8 0x80152744 + 1, 3 columns.
 *   Pass 1: boxes except (0,0) at (s4*60 + 0x46, s6*14 + 0x24), 60 x 14, {0,0,0,0xC0} tinted for s4, s6 > 0 by
 *   the team s8 0x8012E67C [s8 0x80143F53 [s6]] (0 byte 2, 1 byte 0, 2 bytes 1+0, 3 byte 1). render_helper (0),
 *   0x80118E20 = 0x80118E24 = 1, lock (0xB). Pass 2 (cells except (0,0)): col 0: lock (0xB), player
 *   v = s8 0x80143F53 [s6]; v < s16 0x8014A108: colour s32 0x801146AC [team], name **(0x8014A160 + 0x4C v) +
 *   0x14; else colour 4, 0x80120354 ("DRONE"); copied (0x3C) to sp+0x40, at (0x64, s6*14 + 0x2B). Row 0: colour
 *   1, headers *(*0x8017A4E4 + 0x208) / + 0x30. Other cells: colour 1, sprintf (sp+0x130, 0x8012035C "%d", n):
 *   col 1 n = s8 0x80152BBB [0x3B8 u8 0x8014A118 [0x4C v]]; col 2 n = sum over k < players of
 *   |s8 0x80149428 [4 k + v]|; printed at (s4*60 + 0x64, s6*14 + 0x2B). The string pointer is kept in sp+0x158.
 *   render_helper (-1), 0x80118E24 = 3, 0x80118E20 = 0.
 *
 * fe10-mutate targets: end_msg,end_hs,end_stunt,end_battle ; funcs: lock,bgbox,width,colour,text,box4,tint4,msg_box_draw,hs_rec,hs_text,hs_key,hs_entry_draw,stunt_results_draw,battle_results_draw */
#include "runtime/pp_rt.h"
#include <string.h>

#define CI(addr, sig, lbl, n, ...) pp_call_i(addr, sig, lbl, n, ##__VA_ARGS__)
#define CV(addr, sig, lbl, n, ...) pp_call_v(addr, sig, lbl, n, ##__VA_ARGS__)
#define A pp_ai

#define MESGQ 0x801461D0u

static u32 lock(u32 font)
{
    CI(0x80007270u, "iii", "osRecvMesg", 3, A(MESGQ), A(0), A(1));
    u32 v = CI(0x800B4200u, "i", "text_font_set", 1, A(font));
    CI(0x800075E0u, "iii", "osSendMesg", 3, A(MESGQ), A(0), A(0));
    return v;
}

static void bgbox(u32 x, u32 w, u32 col, u32 y, u32 h)
{
    CV(0x80100D5Cu, "iiiii", "results_cell_box_draw", 5, A(x), A(w), A(col), A(y), A(h));
}

static u32 width(u32 s) { return CI(0x800B3FA4u, "ii", "text_width", 2, A(s), A(0xFFFFFFFFu)); }
static void colour(u32 c) { CV(0x800B74A0u, "i", "text_color_set", 1, A(c)); }
static void text(s32 x, s32 y, u32 s) { CV(0x800B71D4u, "iii", "text_draw", 3, A((u32)(s32)(s16)x), A((u32)(s32)(s16)y), A(s)); }

/* {0,0,0,0xC0}; then for a tinted cell team 0 -> byte 2, 1 -> byte 0, 2 -> bytes 1+0, 3 -> byte 1 */
static void box4(u32 c)
{
    pp_st_u8(c + 0, 0);
    pp_st_u8(c + 1, 0);
    pp_st_u8(c + 2, 0);
    pp_st_u8(c + 3, 0xC0);
}
static void tint4(u32 c, s32 team)
{
    if (team == 0) pp_st_u8(c + 2, 0x80);
    else if (team == 1) pp_st_u8(c + 0, 0x80);
    else if (team == 2) { pp_st_u8(c + 1, 0x80); pp_st_u8(c + 0, 0x80); }
    else if (team == 3) pp_st_u8(c + 1, 0x80);
}

/* ---- 0x800B438C ------------------------------------------------------------------------------ */
void msg_box_draw(void)
{
    PP_FRAME_ROM(fp, 0x98);
    lock(0xD);
    u32 buf = fp + 0x48, w;
    if (pp_ld_s8(0x80117350u) != 0) {
        CV(0x800B4360u, "iiii", "text_sprintf", 4, A(buf), A(0x801210B0u), A(pp_ld_u32(0x8015698Cu) + 1),
           A(pp_ld_u32(pp_ld_u32(0x8017A4E4u) + 0x3A4)));
        w = width(buf);
    } else {
        u32 st = pp_ld_u32(0x801170FCu);
        if (st == 7 || st == 8) {
            u32 tab = pp_ld_u32(0x8017A4F0u) + 4u * pp_ld_u16(pp_ld_u32(0x8017A4ECu) + 0x70);
            w = width(pp_ld_u32(tab + 4u * st));
        } else if (st == 6) {
            w = 0;
        } else {
            u32 name = pp_ld_u32(pp_ld_u32(0x8014A160u + 0x4Cu * pp_ld_u32(0x8015698Cu))) + 0x14;
            u32 tab = pp_ld_u32(0x8017A4F0u) + 4u * pp_ld_u16(pp_ld_u32(0x8017A4ECu) + 0x70);
            CV(0x800B4360u, "iiii", "text_sprintf", 4, A(buf), A(0x801210C4u), A(name), A(pp_ld_u32(tab)));
            w = width(buf);
        }
    }
    s32 x = pp_ld_s16(0x80117280u), y = pp_ld_s16(0x80117282u);
    if (pp_ld_u32(0x8011734Cu) == 0)
        pp_st_u32(0x8011734Cu, CI(0x800B3B4Cu, "iiiiiiii", "ui_box_create", 8, A((u32)-0x14), A(0), A((u32)-10), A(10),
                                 A(0xB0), A(0), A(0), A(0)));
    if (w == 0) {
        CV(0x800B39BCu, "iiiii", "ui_box_move", 5, A(pp_ld_u32(0x8011734Cu)), A((u32)-0x14), A(0), A((u32)-10), A(10));
        return;
    }
    s32 h = (s32)CI(0x800B3F50u, "", "text_line_height", 0);
    s32 half = (s32)w / 2;
    CV(0x800B39BCu, "iiiii", "ui_box_move", 5, A(pp_ld_u32(0x8011734Cu)), A((u32)(x - half - 8)), A((u32)(y - 4)),
       A((u32)(half + x + 8)), A((u32)(h + y + 4)));
}

/* ---- 0x80104704 ------------------------------------------------------------------------------ */
static u32 hs_rec(s32 p) { return 0x801148E8u + 0x30u * (u32)(s32)pp_ld_s16(0x80151AD0u) + 12u * (u32)p; }

/* centred text: x - (width >> 1) */
static void hs_text(s32 x, s32 y, u32 s)
{
    u32 w = width(s);
    text((s32)((u32)x - (w >> 1)), y, s);
}

/* one of the three keys: colour 0x16 when the cursor is on it, else 0x10 */
static void hs_key(s32 cur, s32 key, s32 x, s32 y, u32 s)
{
    colour(cur == key ? 0x16 : 0x10);
    hs_text(x, y, s);
}

void hs_entry_draw(s32 p)
{
    PP_FRAME_ROM(fp, 0x88);
    lock(0xC);
    u32 b = hs_rec(p);
    s32 y = pp_ld_s16(b - 0x2E), x = pp_ld_s16(b - 0x28);
    pp_st_u8(fp + 0x85, 0);
    colour(1);
    u32 w = width(pp_ld_u32(pp_ld_u32(0x8017A4E4u) + 0x258));
    text((s32)((u32)x - (w >> 1)), y + 4, pp_ld_u32(pp_ld_u32(0x8017A4E4u) + 0x258));   /* the ROM re-reads the pointer */
    b = hs_rec(p);
    y = pp_ld_s16(b - 0x2E); x = pp_ld_s16(b - 0x28);
    colour(0x16);
    hs_text(x, y + 0xF, 0x80143A50u + 13u * (u32)p);
    b = hs_rec(p);
    y = pp_ld_s16(b - 0x2E) + 0x1E; x = pp_ld_s16(b - 0x28);
    s32 fy = (s16)y;
    u32 cur = 0x80144010u + 2u * (u32)p;
    pp_st_u32(fp + 0x18, cur);
    s32 cx = x - 0x30;
    for (s32 i = 0; i != 0x36; i++) {
        pp_st_u8(fp + 0x84, pp_ld_u8(pp_ld_u32(0x80117420u) + (u32)i));
        colour(pp_ld_s16(cur) == i ? 0x16 : 1);
        hs_text(cx, fy, fp + 0x84);
        cx += 0xC;
        if ((i + 1) % 9 == 0) {
            y += 0xA;
            cx = pp_ld_s16(hs_rec(p) - 0x28);
            fy = (s16)y;
            cx -= 0x30;
        }
    }
    s32 kx = pp_ld_s16(hs_rec(p) - 0x28) - 0x24;
    hs_key(pp_ld_s16(cur), -3, kx, fy, 0x801149B0u);
    kx += 0x24;
    hs_key(pp_ld_s16(cur), -2, kx, fy, 0x801149A8u);
    kx += 0x24;
    hs_key(pp_ld_s16(cur), -1, kx, fy, 0x801149ACu);
}

/* ---- 0x80102448 ------------------------------------------------------------------------------ */
void stunt_results_draw(void)
{
    PP_FRAME_ROM(fp, 0x178);
    s32 cols = pp_ld_s16(0x8014A108u) + 1;
    pp_st_u32(fp + 0x13C, 0xD);
    pp_st_u32(fp + 0x138, (u32)cols);
    u32 col = fp + 0x124;
    for (s32 r = 0; r < 0xD; r++) {
        if ((s32)pp_ld_u32(fp + 0x138) <= 0) continue;
        for (s32 c = 0; c != (s32)pp_ld_u32(fp + 0x138); c++) {
            if (r == 0 && c == 0) continue;
            s32 n = (s32)pp_ld_u32(fp + 0x138);
            s32 y = r * 14 + 0x13, x = 0xA0 - n * 60 / 2, xo = c * 60, ys = y;
            if (r >= 3) {
                if (r == 3 && c == 0) {
                    box4(col);
                    bgbox((u32)(x + xo), (u32)(n * 60), col, (u32)y, 7);
                }
                ys = y + 7;
            }
            box4(col);
            if (c > 0 && r > 0) tint4(col, c - 1);
            bgbox((u32)(x + xo), 0x3C, col, (u32)ys, 0xE);
        }
    }
    CV(0x800B65B4u, "f", "text_depth_set", 1, pp_af(0.0f));
    pp_st_u32(0x80118E20u, 1);
    pp_st_u32(0x80118E24u, 1);
    lock(0xB);
    u32 num = fp + 0x140;
    s32 r = 0;
    do {
        s32 n = (s32)pp_ld_u32(fp + 0x138);
        if (n > 0) {
            s32 c = 0;
            do {
                if (r == 0 && c == 0) { c++; continue; }
                s32 ys = r * 14 + 0x13;
                if (r >= 3) ys += 7;
                u32 s2 = 0;
                if (r == 0) {
                    s32 x = 0xA0 - n * 60 / 2;
                    u32 rec = 0x8014A118u + 0x4Cu * (u32)c;
                    colour(pp_ld_u32(0x801146A8u + 4u * (u32)c));
                    s2 = pp_ld_u32(pp_ld_u32(rec - 4)) + 0x14;
                    CV(0x800BE7BCu, "iii", "race_position_update", 3, A(fp + 0x70), A(s2), A(0x3C));
                    text(x + c * 60 + 0x1E, ys + 7, fp + 0x70);
                } else {
                    if (c == 0) {
                        lock(0xC);
                        if (r == 1) { colour(1); s2 = pp_ld_u32(pp_ld_u32(0x8017A4E4u) + 0x208); }
                        else if (r == 2) { colour(1); s2 = pp_ld_u32(pp_ld_u32(0x8017A4E4u) + 0x354); }
                        else {
                            s2 = num;
                            colour(1);
                            u32 t = pp_ld_u32(0x8017A4F0u) + 4u * pp_ld_u16(pp_ld_u32(0x8017A4ECu) + 0x4A) + 4u * (u32)r;
                            CV(0x800B4360u, "ii", "text_sprintf", 2, A(num), A(pp_ld_u32(t - 0xC)));
                        }
                    } else if (r == 1) {
                        s2 = num;
                        colour(1);
                        CV(0x800B4360u, "iii", "text_sprintf", 3, A(num), A(0x80120390u), A(pp_ld_u32(0x80152038u + 0x78u * (u32)c - 0x64)));
                    } else if (r == 2) {
                        s2 = num;
                        colour(1);
                        CV(0x800B4360u, "iii", "text_sprintf", 3, A(num), A(0x80120394u), A(pp_ld_u32(0x80152038u + 0x78u * (u32)c - 0x70)));
                    } else {
                        s2 = num;
                        colour(1);
                        CV(0x800B4360u, "iii", "text_sprintf", 3, A(num), A(0x80120398u),
                           A((u32)(s32)pp_ld_s16(0x80152038u + 0x78u * (u32)c + 2u * (u32)r - 0x36)));
                    }
                    s32 m = (s32)pp_ld_u32(fp + 0x138);
                    text((s32)((u32)c * 60u) - (s32)((u32)m * 60u) / 2 + 0xBE, ys + 7, s2);
                }
                lock(0xB);
                n = (s32)pp_ld_u32(fp + 0x138);
                c++;
            } while (c != n);
        }
        r++;
    } while (r != (s32)pp_ld_u32(fp + 0x13C));
    CV(0x800B65B4u, "f", "text_depth_set", 1, pp_af(-1.0f));
    pp_st_u32(0x80118E24u, 3);
    pp_st_u32(0x80118E20u, 0);
}

/* ---- 0x80101904 ------------------------------------------------------------------------------ */
void battle_results_draw(void)
{
    PP_FRAME_ROM(fp, 0x168);
    s32 rows = pp_ld_s8(0x80152744u) + 1;
    pp_st_u32(fp + 0x12C, (u32)rows);
    pp_st_u32(fp + 0x128, 3);
    u32 col = fp + 0x114;
    if (rows > 0) {
        for (s32 r = 0; r != (s32)pp_ld_u32(fp + 0x12C); r++)
            for (s32 c = 0; c != (s32)pp_ld_u32(fp + 0x128); c++) {
                if (r == 0 && c == 0) continue;
                box4(col);
                if (c > 0 && r > 0) tint4(col, pp_ld_s8(0x8012E67Cu + (u32)(s32)pp_ld_s8(0x80143F53u + (u32)r)));
                bgbox((u32)(c * 60 + 0x46), 0x3C, col, (u32)(r * 14 + 0x24), 0xE);
            }
    }
    CV(0x800B65B4u, "f", "text_depth_set", 1, pp_af(0.0f));
    pp_st_u32(0x80118E20u, 1);
    pp_st_u32(0x80118E24u, 1);
    lock(0xB);
    if ((s32)pp_ld_u32(fp + 0x12C) <= 0) goto done;
    u32 s1 = pp_ld_u32(fp + 0x158);
    for (s32 r = 0; r != (s32)pp_ld_u32(fp + 0x12C); r++)
        for (s32 c = 0; c != (s32)pp_ld_u32(fp + 0x128); c++) {
            if (r == 0 && c == 0) continue;
            if (c == 0) {
                s32 y = (s16)(r * 14 + 0x2B);
                u32 s5 = (u32)r + 0x80143F54u;
                lock(0xB);
                s32 v = pp_ld_s8(s5 - 1);
                if (v < pp_ld_s16(0x8014A108u)) {
                    colour(pp_ld_u32(0x801146ACu + 4u * (u32)(s32)pp_ld_s8(0x8012E67Cu + (u32)v)));
                    s32 q = pp_ld_s8(s5 - 1);
                    s1 = pp_ld_u32(pp_ld_u32(0x8014A160u + 0x4Cu * (u32)q)) + 0x14;
                } else {
                    s1 = 0x80120354u;
                    colour(4);
                }
                CV(0x800BE7BCu, "iii", "race_position_update", 3, A(fp + 0x40), A(s1), A(0x3C));
                text(0x64, y, fp + 0x40);
                continue;
            }
            if (r == 0) {
                if (c == 1) { colour(1); s1 = pp_ld_u32(pp_ld_u32(0x8017A4E4u) + 0x208); }
                else if (c == 2) { colour(1); s1 = pp_ld_u32(pp_ld_u32(0x8017A4E4u) + 0x30); }
            } else {
                s32 n = 0;
                s1 = fp + 0x130;
                if (c == 1) {
                    s32 v = pp_ld_s8(0x80143F53u + (u32)r);
                    n = pp_ld_s8(0x80152BBBu + 0x3B8u * pp_ld_u8(0x8014A118u + 0x4Cu * (u32)v));
                } else if (c == 2) {
                    s32 np = pp_ld_s16(0x8014A108u);
                    if (np > 0) {
                        u32 v1 = 0x80149428u, end = (u32)np * 4u + v1;
                        u32 a0 = (u32)(s32)pp_ld_s8(0x80143F53u + (u32)r) + v1;
                        do {
                            s32 e = pp_ld_s8(a0);
                            v1 += 4;
                            a0 += 4;
                            n += e < 0 ? -e : e;
                        } while (v1 < end);
                    }
                }
                colour(1);
                CV(0x800B4360u, "iii", "text_sprintf", 3, A(fp + 0x130), A(0x8012035Cu), A((u32)n));
            }
            text(c * 60 + 0x64, r * 14 + 0x2B, s1);
        }
    pp_st_u32(fp + 0x158, s1);
done:
    CV(0x800B65B4u, "f", "text_depth_set", 1, pp_af(-1.0f));
    pp_st_u32(0x80118E24u, 3);
    pp_st_u32(0x80118E20u, 0);
}

#define RET0 PPRet r; memset(&r, 0, sizeof r)
static PPRet t_msg(const PPArg *a) { RET0; (void)a; msg_box_draw(); return r; }
static PPRet t_hs(const PPArg *a) { RET0; hs_entry_draw((s32)a[0].v.i); return r; }
static PPRet t_stunt(const PPArg *a) { RET0; (void)a; stunt_results_draw(); return r; }
static PPRet t_battle(const PPArg *a) { RET0; (void)a; battle_results_draw(); return r; }
static const PPPortInfo e_800B438C = { "pause_msg_box_update", 0x800B438Cu, "", 'v', 32, t_msg, 'h' };
static const PPPortInfo e_80104704 = { "highscore_name_entry_draw", 0x80104704u, "i", 'v', 32, t_hs, 'h' };
static const PPPortInfo e_80102448 = { "results_stunts_table_draw", 0x80102448u, "", 'v', 32, t_stunt, 'h' };
static const PPPortInfo e_80101904 = { "results_standings_battle_draw", 0x80101904u, "", 'v', 32, t_battle, 'h' };
const PPPortInfo *const fe10_ptend_entries[] = { &e_800B438C, &e_80104704, &e_80102448, &e_80101904, NULL };

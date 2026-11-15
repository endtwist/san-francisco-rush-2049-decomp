/* gamecore/frontend/fe10_ptres.c — lane b13a "playthrough" (docs/095): main-image results-screen / pause
 * drawers, hand-ported 1:1 from the ROM disassembly (tools/playable/mdis.py ADDR fn; dumps/b13a/dis/ADDR.s).
 * Every ROM store and call kept in ROM order; every value read from the mirror (no ROM data compiled in).
 * Registered (origin 'h') through gamecore/ported/hand/playthru_adapters.c. Names: docs/088 Appendix A.
 *
 * Shared helpers: lock(font) = osRecvMesg (0x801461D0, 0, 1); 0x800B4200 slot_state_setup (font in s2, its
 * IPA register); osSendMesg (0x801461D0, 0, 0). bgbox = 0x80100D5C (IPA: t1 x, t2 w, a2 colour bytes, t3 y,
 * t4 h; ported in wave2/world as "iiiii" (t1, t2, a2, t3, t4)). DL / time formatting as in the ROM.
 *
 * 0x80100E58 results_standings_race_draw (IPA leaf of 0x8010221C / 0x80102F30; frame 0x210; uses s0..s7, fp,
 *   f20..f24 unsaved — the caller's frame saves them; no argument). rows = s16 0x8014A108 + 1 (players + header
 *   row); cols = 3 if s16 0x801543CA == 1, else 4 unless game mode s32 0x8014A110 == 3 (circuit) and s8
 *   0x80152907 [u8 0x801543D4 * 0x3B8] == 0 (then 3). Pass 1: a background box per cell except (0,0):
 *   x = 0xA0 - cols*60/2 + col*60, y = row*14 + 0x24, w 0x3C, h 0xE; colour bytes {0,0,0,0xC0} at sp+0x1BC,
 *   for row > 0 && col > 0 tinted by the row's player s8 0x80143F53 [row] (0: byte 2, 1: byte 0, 2: bytes 1+0, 3: byte 1 = 0x80).
 *   Then render_helper (0.0f), 0x80118E20 = 0x80118E24 = 1, lock (0xB). Pass 2 (cells except (0,0)): col 0
 *   (row > 0): lock (0xB), player p = s8 0x80143F53 [row]; p < players: colour s32 0x801146AC [p], name =
 *   *(*(0x8014A160 + 0x4C p)) + 0x14; else colour 4 and the string 0x8012031C; copied (0x800BE7BC, 0x3C) to
 *   sp+0xD0 and drawn at (x + 0x1E, row*14 + 0x2B). Row 0: lock (0xB), colour 1, headers *(*0x8017A4E4 +
 *   0x340 / 0x348 / 0x58) for cols 1 / 2 / 3. Col 1: if u8 0x80144018 [p] == s16 0x80152734 (laps done):
 *   the f32 time 0x80152908 [p * 0x3B8] as sprintf (sp+0x1D8, 0x80120324, (u32)(t/60), (u32)t % 60,
 *   (u32)(t*1000) % 1000) under lock (3), colour 1; else lock (0xB), colour 1, *(*0x8017A4E4 + 0x35C) (DNF).
 *   Col 2: u8 0x80144018 [p] != 0: best lap f32 0x80144DA8 [p] the same way with 0x80120334; else DNF.
 *   Col 3: lock (0xB), colour 1, the string table entry *(*0x8017A4F0 + 4 * s8 0x80152906 [car * 0x3B8] +
 *   4 * u16 *(*0x8017A4EC + 0x6C)), car = s16 0x8014AA16 [p * 0x808]. Every non-0 col: the string at
 *   ((s16)(col*60 - cols*60/2 + 0xBE), (s16)(row*14 + 0x2B)). End: s6 kept in sp+0x200, render_helper
 *   (-1.0f), 0x80118E24 = 3, 0x80118E20 = 0.
 *
 * fe10-mutate targets: res_race,res_lap ; funcs: lock,f2u,timefmt,bgbox,cell_colour,rs_race_draw,lap_colour,lap_table,rs_lap_draw */
#include "ported/rt/pp_rt.h"
#include <string.h>

#define CI(addr, sig, lbl, n, ...) pp_call_i(addr, sig, lbl, n, ##__VA_ARGS__)
#define CV(addr, sig, lbl, n, ...) pp_call_v(addr, sig, lbl, n, ##__VA_ARGS__)
#define A pp_ai

#define MESGQ 0x801461D0u

/* osRecvMesg / 0x800B4200 (font in s2) / osSendMesg on 0x801461D0 */
static u32 lock(u32 font)
{
    CI(0x80007270u, "iii", "osRecvMesg", 3, A(MESGQ), A(0), A(1));
    u32 v = CI(0x800B4200u, "i", "slot_state_setup", 1, A(font));
    CI(0x800075E0u, "iii", "osSendMesg", 3, A(MESGQ), A(0), A(0));
    return v;
}

/* IDO float -> unsigned (trunc.w under RZ; >= 2^31 via the bias; negative -> 0xFFFFFFFF) */
static u32 f2u(f32 v) { return pp_f2i_u32((f64)v); }

/* sprintf (buf, fmt, (u32)(t/60), (u32)t % 60, (u32)(t*1000) % 1000); fifth word at sp+0x10 */
static void timefmt(u32 fp, u32 buf, u32 fmt, f32 t)
{
    u32 a2 = f2u(t / 60.0f);
    u32 a3 = f2u(t) % 0x3Cu;
    u32 ms = f2u(t * 1000.0f) % 0x3E8u;
    pp_st_u32(fp + 0x10, ms);
    CV(0x800B4360u, "iiiii", "fcvt_wrapper", 5, A(buf), A(fmt), A(a2), A(a3), A(ms));
}

static void bgbox(u32 x, u32 w, u32 col, u32 y, u32 h)
{
    CV(0x80100D5Cu, "iiiii", "func_80100D5C", 5, A(x), A(w), A(col), A(y), A(h));
}

/* the colour bytes of a standings cell: {0,0,0,0xC0}, tinted by the player's team s8 for row, col > 0 */
static void cell_colour(u32 c, s32 tint, s32 team)
{
    pp_st_u8(c + 0, 0);
    pp_st_u8(c + 1, 0);
    pp_st_u8(c + 2, 0);
    pp_st_u8(c + 3, 0xC0);
    if (!tint) return;
    if (team == 0) pp_st_u8(c + 2, 0x80);
    else if (team == 1) pp_st_u8(c + 0, 0x80);
    else if (team == 2) { pp_st_u8(c + 1, 0x80); pp_st_u8(c + 0, 0x80); }
    else if (team == 3) pp_st_u8(c + 1, 0x80);
}

/* 0x80100E58 */
void rs_race_draw(void)
{
    PP_FRAME_ROM(fp, 0x210);
    s32 rows = pp_ld_s16(0x8014A108u) + 1;
    pp_st_u32(fp + 0x1D4, (u32)rows);
    s32 cols;
    if (pp_ld_s16(0x801543CAu) == 1) cols = 3;
    else if (pp_ld_s32(0x8014A110u) != 3) cols = 4;
    else cols = pp_ld_s8(0x80152907u + 0x3B8u * pp_ld_u8(0x801543D4u)) != 0 ? 4 : 3;
    pp_st_u32(fp + 0x1D0, (u32)cols);
    u32 col = fp + 0x1BC;
    /* pass 1: background boxes */
    for (s32 r = 0; r < rows; r++)
        for (s32 c = 0; c < cols; c++) {
            if (r == 0 && c == 0) continue;
            s32 x = 0xA0 - cols * 60 / 2;
            s32 y = r * 14 + 0x24;
            s32 s1 = c * 60;
            cell_colour(col, c > 0 && r > 0, (c > 0 && r > 0) ? pp_ld_s8(0x80143F53u + (u32)r) : 0);
            pp_st_u32(fp + 0x1CC, (u32)r);
            bgbox((u32)(x + s1), 0x3C, col, (u32)y, 0xE);
        }
    pp_st_u32(fp + 0x1CC, 0);
    CV(0x800B65B4u, "f", "render_helper", 1, pp_af(0.0f));
    pp_st_u32(0x80118E20u, 1);
    pp_st_u32(0x80118E24u, 1);
    lock(0xB);
    if (rows <= 0) goto done;
    u32 s6 = pp_ld_u32(fp + 0x200);
    for (s32 r = 0; r != rows; pp_st_u32(fp + 0x1CC, (u32)++r)) {
        for (s32 c = 0; c < cols; c++) {
            if (r == 0 && c == 0) continue;
            if (c == 0) {
                s32 y = (s16)(r * 14 + 0x2B);
                s32 x = 0xA0 - cols * 60 / 2;
                u32 s4 = (u32)r + 0x80143F54u;
                pp_st_u32(fp + 0x28, 0);
                pp_st_u32(fp + 0x24, (u32)y);
                lock(0xB);
                s32 p = pp_ld_s8(s4 - 1);
                if (p < pp_ld_s16(0x8014A108u)) {
                    CV(0x800B74A0u, "i", "dispatch_handler", 1, A(pp_ld_u32(0x801146ACu + 4u * (u32)p)));
                    s32 q = pp_ld_s8(s4 - 1);
                    s6 = pp_ld_u32(pp_ld_u32(0x8014A160u + 0x4Cu * (u32)q)) + 0x14;
                } else {
                    s6 = 0x8012031Cu;
                    CV(0x800B74A0u, "i", "dispatch_handler", 1, A(4));
                }
                CV(0x800BE7BCu, "iii", "race_position_update", 3, A(fp + 0xD0), A(s6), A(0x3C));
                CV(0x800B71D4u, "iii", "state_utility", 3, A((u32)(s32)(s16)(x + 0x1E)), A((u32)y), A(fp + 0xD0));
                continue;
            }
            if (r == 0) {
                lock(0xB);
                CV(0x800B74A0u, "i", "dispatch_handler", 1, A(1));
                if (c == 1) s6 = pp_ld_u32(pp_ld_u32(0x8017A4E4u) + 0x340);
                else if (c == 2) s6 = pp_ld_u32(pp_ld_u32(0x8017A4E4u) + 0x348);
                else if (c == 3) s6 = pp_ld_u32(pp_ld_u32(0x8017A4E4u) + 0x58);
            } else if (c == 1) {
                s32 p = pp_ld_s8(0x80143F53u + (u32)r);
                if (pp_ld_s16(0x80152734u) == (s32)pp_ld_u8(0x80144018u + (u32)p)) {
                    f32 t = pp_ld_f32(0x80152908u + 0x3B8u * (u32)p);
                    s6 = fp + 0x1D8;
                    lock(3);
                    CV(0x800B74A0u, "i", "dispatch_handler", 1, A(1));
                    timefmt(fp, fp + 0x1D8, 0x80120324u, t);
                } else {
                    lock(0xB);
                    CV(0x800B74A0u, "i", "dispatch_handler", 1, A(1));
                    s6 = pp_ld_u32(pp_ld_u32(0x8017A4E4u) + 0x35C);
                }
            } else if (c == 2) {
                s32 p = pp_ld_s8(0x80143F53u + (u32)r);
                if (pp_ld_u8(0x80144018u + (u32)p) != 0) {
                    f32 t = pp_ld_f32(0x80144DA8u + 4u * (u32)p);
                    s6 = fp + 0x1D8;
                    lock(3);
                    CV(0x800B74A0u, "i", "dispatch_handler", 1, A(1));
                    timefmt(fp, fp + 0x1D8, 0x80120334u, t);
                } else {
                    lock(0xB);
                    CV(0x800B74A0u, "i", "dispatch_handler", 1, A(1));
                    s6 = pp_ld_u32(pp_ld_u32(0x8017A4E4u) + 0x35C);
                }
            } else if (c == 3) {
                u32 s4 = (u32)r + 0x80143F54u;
                lock(0xB);
                CV(0x800B74A0u, "i", "dispatch_handler", 1, A(1));
                s32 p = pp_ld_s8(s4 - 1);
                s32 car = pp_ld_s16(0x8014AA16u + 0x808u * (u32)p);
                s32 k = pp_ld_s8(0x80152906u + 0x3B8u * (u32)car);
                u32 tab = pp_ld_u32(0x8017A4F0u) + 4u * (u32)k;
                s6 = pp_ld_u32(tab + 4u * pp_ld_u16(pp_ld_u32(0x8017A4ECu) + 0x6C));
            }
            s32 x = (s32)((u32)c * 60u) - cols * 60 / 2 + 0xBE;
            CV(0x800B71D4u, "iii", "state_utility", 3, A((u32)(s32)(s16)x), A((u32)(s32)(s16)(r * 14 + 0x2B)), A(s6));
        }
    }
    pp_st_u32(fp + 0x200, s6);
done:
    CV(0x800B65B4u, "f", "render_helper", 1, pp_af(-1.0f));
    pp_st_u32(0x80118E24u, 3);
    pp_st_u32(0x80118E20u, 0);
}

/* the colour bytes of a lap-table cell: {0,0,0,0xC0}, tinted by the column's player s0 - 1 */
static void lap_colour(u32 c, s32 s0, s32 s3)
{
    pp_st_u8(c + 0, 0);
    pp_st_u8(c + 1, 0);
    pp_st_u8(c + 2, 0);
    pp_st_u8(c + 3, 0xC0);
    if (s0 <= 0 || s3 <= 0) return;
    if (s0 == 1) { pp_st_u8(c + 2, 0x80); return; }
    s32 v = s0 - 1;
    if (v == 1) pp_st_u8(c + 0, 0x80);
    else if (v == 2) { pp_st_u8(c + 1, 0x80); pp_st_u8(c + 0, 0x80); }
    else if (v == 3) pp_st_u8(c + 1, 0x80);
}

/* 0x80102F30 lap-time table body (game modes 0 / 2 / 3 / 5 via the jump table) */
static void lap_table(u32 fp)
{
    s32 rows = pp_ld_s16(0x80152734u) + 3;
    s32 cols = pp_ld_s16(0x8014A108u) + 1;
    pp_st_u32(fp + 0x23C, (u32)rows);
    pp_st_u32(fp + 0x238, (u32)cols);
    u32 s1 = fp + 0x224;
    for (s32 s3 = 0; s3 < rows; s3++)
        for (s32 s0 = 0; s0 < cols; s0++) {
            if (s3 == 0 && s0 == 0) continue;
            s32 t3 = s3 * 16 - rows * 16 / 2 + 0x6E;
            s32 w = cols * 60;
            s32 s7 = 0xA0 - w / 2, x = s0 * 60;
            pp_st_u32(fp + 0x26C, (u32)t3);
            if (s3 >= 3) {
                if (s3 == 3 && s0 == 0) {
                    pp_st_u8(s1 + 0, 0);
                    pp_st_u8(s1 + 1, 0);
                    pp_st_u8(s1 + 2, 0);
                    pp_st_u8(s1 + 3, 0xC0);
                    bgbox((u32)(s7 + x), (u32)w, s1, (u32)t3, 8);
                }
                pp_st_u32(fp + 0x26C, (u32)(t3 + 8));
            }
            lap_colour(s1, s0, s3);
            bgbox((u32)(s7 + x), 0x3C, s1, pp_ld_u32(fp + 0x26C), 0x10);
        }
    CV(0x800B65B4u, "f", "render_helper", 1, pp_af(0.0f));
    pp_st_u32(0x80118E20u, 1);
    pp_st_u32(0x80118E24u, 1);
    pp_st_u32(fp + 0x234, 0);
    lock(0xB);
    if (rows <= 0) return;
    u32 s5 = 0;
    for (s32 s3 = 0; s3 != rows; s3++)
        for (s32 s0 = 0; s0 < cols; s0++) {
            if (s3 == 0 && s0 == 0) continue;
            s32 t3 = s3 * 16 - rows * 16 / 2 + 0x6E;
            pp_st_u32(fp + 0x26C, (u32)t3);
            if (s3 >= 3) pp_st_u32(fp + 0x26C, (u32)(t3 + 8));
            pp_st_u32(fp + 0x230, (u32)s0);
            pp_st_u32(fp + 0x234, (u32)s3);
            if (s3 == 0) {
                s32 s7 = 0xA0 - cols * 60 / 2;
                lock(0xB);
                CV(0x800B74A0u, "i", "dispatch_handler", 1, A(pp_ld_u32(0x801146ACu + 4u * (u32)s0 - 4)));
                s5 = pp_ld_u32(pp_ld_u32(0x8014A118u + 0x4Cu * (u32)s0 - 4)) + 0x14;
                CV(0x800BE7BCu, "iii", "race_position_update", 3, A(fp + 0x128), A(s5), A(0x3C));
                CV(0x800B71D4u, "iii", "state_utility", 3, A((u32)(s32)(s16)(s7 + s0 * 60 + 0x1E)),
                   A((u32)(s32)(s16)(pp_ld_u32(fp + 0x26C) + 8)), A(fp + 0x128));
                continue;
            }
            if (s0 == 0) {
                lock(0xB);
                if (s3 == 1) {
                    CV(0x800B74A0u, "i", "dispatch_handler", 1, A(1));
                    s5 = pp_ld_u32(pp_ld_u32(0x8017A4E4u) + 0x340);
                } else if (s3 == 2) {
                    CV(0x800B74A0u, "i", "dispatch_handler", 1, A(1));
                    s5 = pp_ld_u32(pp_ld_u32(0x8017A4E4u) + 0x348);
                } else {
                    s5 = fp + 0x240;
                    CV(0x800B74A0u, "i", "dispatch_handler", 1, A(1));
                    CV(0x800B4360u, "iii", "fcvt_wrapper", 3, A(fp + 0x240), A(pp_ld_u32(pp_ld_u32(0x8017A4E4u) + 0x334)),
                       A((u32)(s3 - 2)));
                }
            } else {
                u32 s4 = 0x8014A118u + 0x4Cu * (u32)s0;
                u32 v = pp_ld_u8(s4 - 0x4C);
                f32 t = 0.0f; u32 fmt = 0; int ok;
                if (s3 == 1) {
                    ok = pp_ld_s16(0x80152734u) == (s32)pp_ld_u8(0x80144018u + v);
                    if (ok) { t = pp_ld_f32(0x80152908u + 0x3B8u * v); fmt = 0x80120360u; }
                } else if (s3 == 2) {
                    ok = pp_ld_u8(0x80144018u + pp_ld_u8(s4 - 0x4C)) != 0;
                    if (ok) { t = pp_ld_f32(0x80144DA4u + 4u * (u32)s0); fmt = 0x80120370u; }
                } else {
                    ok = s3 - 3 < (s32)pp_ld_u8(0x80144018u + v);
                    if (ok) { t = pp_ld_f32(0x80149A4Cu + 32u * (u32)s0 + 4u * (u32)s3); fmt = 0x80120380u; }
                }
                if (ok) {
                    s5 = fp + 0x240;
                    lock(3);
                    CV(0x800B74A0u, "i", "dispatch_handler", 1, A(1));
                    timefmt(fp, fp + 0x240, fmt, t);
                } else {
                    lock(0xB);
                    CV(0x800B74A0u, "i", "dispatch_handler", 1, A(1));
                    s5 = pp_ld_u32(pp_ld_u32(0x8017A4E4u) + 0x35C);
                }
            }
            CV(0x800B71D4u, "iii", "state_utility", 3, A((u32)(s32)(s16)((s32)((u32)s0 * 60u) - cols * 60 / 2 + 0xBE)),
               A((u32)(s32)(s16)(pp_ld_u32(fp + 0x26C) + 8)), A(s5));
        }
}

/* 0x80102F30 results page callback (frame 0x280; a0 stored in the caller's home slot; returns 1) */
s32 rs_lap_draw(u32 a0)
{
    PP_FRAME_ROM(fp, 0x280);
    pp_st_u32(fp + 0x280, a0);
    u32 st = pp_ld_u32(0x80138870u);
    if (st == 1) {
        CV(0x8010221Cu, "", "func_8010221C", 0);
        return 1;
    }
    if (st != 2) return 1;
    u32 m = pp_ld_u32(0x8014A110u);
    if (m >= 7) return 1;
    u32 tgt = pp_ld_u32(0x80124864u + 4u * m);   /* the ROM's jump table */
    switch (tgt) {
    case 0x80102FC4u: CV(0x80102448u, "", "func_80102448", 0); return 1;
    case 0x80102FD4u: CV(0x80102980u, "", "func_80102980", 0); return 1;
    case 0x80102FE4u: break;
    case 0x80103CD8u: return 1;
    default: pp_fault("0x80102F30: jump-table target outside the function", tgt); return 1;
    }
    lap_table(fp);
    CV(0x800B65B4u, "f", "render_helper", 1, pp_af(-1.0f));
    pp_st_u32(0x80118E24u, 3);
    pp_st_u32(0x80118E20u, 0);
    return 1;
}

#define RET0 PPRet r; memset(&r, 0, sizeof r)
static PPRet t_race(const PPArg *a) { RET0; (void)a; rs_race_draw(); return r; }
static PPRet t_lap(const PPArg *a) { RET0; r.i = (u32)rs_lap_draw(a[0].v.i); return r; }
static const PPPortInfo rs_80102F30 = { "results_laptimes_draw", 0x80102F30u, "i", 'i', 32, t_lap, 'h' };
static const PPPortInfo rs_80100E58 = { "results_standings_race_draw", 0x80100E58u, "", 'v', 32, t_race, 'h' };
const PPPortInfo *const fe10_ptres_entries[] = { &rs_80100E58, &rs_80102F30, NULL };

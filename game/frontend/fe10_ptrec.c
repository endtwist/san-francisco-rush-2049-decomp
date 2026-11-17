/* game/frontend/fe10_ptrec.c — front-end overlay (image A, ovl1) RECORDS / TOTALS screen (front-end
 * state 0x2000), hand-ported 1:1 from the ROM disassembly (tools/playable/mdis.py ADDR fn --dump
 * game/frontend/fixtures/mainmenu.bin.gz), lane b13a "playthrough" (docs/095). Every ROM store and call
 * is kept, in ROM order; every value is read from the mirror (no ROM data compiled in; the only literals are
 * the ROM's own lui/li immediates). Callees that are separate ROM functions (the overlay statics below
 * included) are called through pp_call. Registered for image A (origin 'A') through
 * game/frontend/playthru_adapters.c (fe10_ptrec_entries[]).
 *
 * Screen words (0x803BA7D0..0x803BA880, s = s8, w = s32, f = f32): w 7D0 set up, w 7D4 snap (the scroll
 * animations jump to their targets on the next draw), f 7D8 / f 7DC scroll speeds (title / rows), s 7E0[11]
 * RECORDS rows offered, s 7F0[11] rows shown, s 7FC[2] / 7FE[2] TOTALS rows offered / shown, w 800 the
 * selected Controller Pak note (node of the list 0x8012E6D8 +8 head / +0xC tail; node +0 next, +4 prev,
 * +8 -> data, *data +0x10 = controller), w 804 page (0 RECORDS, 1 TOTALS), w 808 RECORDS cursor, s 80C
 * confirm flag, w 810 TOTALS cursor, w 818[6] TOTALS STATS index per page kind, w 830[4] notes per
 * controller (-4 no controller, -1 no pak, -2 / -3 pak errors), s 84D / 850 / 854 dialog flags,
 * s 858 TRACK value, s 860, w 880 page kind (0..5, from TRACK). Objects: the 24 0x40-byte text records
 * 0x803B5F28.. (+0 kind, +4 handle, +6 s16 text slot, +8 f32 tilt, +0xC matrix, +0x30 position, +0x3C alpha).
 * s8 0x803B6528 = screen set up; s8 0x803B65A4 = controller shown.
 *
 * 0x80394058 fe_rec_screen() (state 0x2000 handler; frame 0x80, saves s0..s7 / fp / f20..f30 for its
 *   callees, which clobber them): not set up: 0x80393B3C. 0x803930B8, 0x80393004. Notes of the shown
 *   controller <= 0: a selected note -> 0x803931C0 (0); 0x803BA800 = 0. B (s8 0x80157244): 0x803932E4,
 *   0x800B5570 (0x10). Page 0: 0x8039338C. Page 1 (TOTALS): held 0x3000: TRACK row (cursor 0) or STATS
 *   row stepped by the repeat word 0x80149784 (0x1000 -1, else 0x2000 +1; 0x800B5F88 (word)), skipping
 *   values whose byte (0x803B6534 [track] / 0x803B6554 [13 kind + stat]) is 0, wrapping (TRACK 0..0x1C,
 *   0x1D with a selected note; STATS 0..12), then 0x80392F28; else 0x400 / 0x800 move the cursor over the
 *   offered rows 0x803BA7FC (0x800B5F4C (word)). Then the STATS index and the cursor are moved onto an
 *   offered value; an edge (0x8015694C & 7): 0x800B5FC4 (edge), 0x803931C0 (0), and a selected note is
 *   released (0x800A3424 (**note +8, 0), 0x800C7308 (note)). Last: 0x803923B0.
 * 0x80393B3C fe_rec_setup() (frame 0x58): page words, 0x803931C0 (0), 0x800B8374; the word 0x803B65A8
 *   into sp+0x4C; every text record without an object (+4 == -1): identity matrix (memcpy 0x8011418C),
 *   text id 0x803B5EF0 [kind] -> 0x80092E2C -> 0x8008E398 (kinds 0..2, 7..11: 0x42000) -> +4,
 *   0x8008E06C, 0x8008AE8C (h, 1, 15), 0x8008B0D8 (h, 0, 15); the title / header texts (0x800B24EC +
 *   0x8008D870) and matrices of the records +0x440 / +0x4C0 / +0x500 / +0x540 / +0x580 (0x800B5898,
 *   0x800B5940, 0x8008B32C, constants 0x803B9454..0x803B946C), set up / snap = 1, 0x800B82C8, the box
 *   0x800B3B4C (-0x14, 0, -0xA, 0xA, 0xC0, 0, 0, 0) -> 0x803B6530, 0x800B37E8 (0, 0, 0x803B6504, 1) ->
 *   0x803B652C, dialog flags 0, 0x803B6528 = 1.
 * 0x8039338C fe_rec_records_input() (frame 0x18): the RECORDS page input: cursor onto an offered row
 *   (rows 3..10 are notes: the selected note follows the shown controller's notes); the dialog
 *   (0x803BA84D / 850 / 854) toggles; held 0x3000: on row 1 the shown controller (0..3) by repeat
 *   0x1000 / 0x2000 (0x80393004, snap); on rows 3..11 the confirm flag; else 0x400 / 0x800 move the
 *   cursor (and the note) up / down. Edge 2 (A): the dialog actions (0x800CD544 delete, 0x800BE6A4
 *   message) or row 0 / note rows: 0x800CCEFC check, 0x800A3424 (.., 1) + 0x803931C0 (1), else the
 *   whole list redrawn (0x800C9404, 0x800F769C / 0x800C734C, 0x800C7308) and 0x803931C0 (1); edge 5
 *   (B / START): close a dialog or leave (0x803932E4, 0x800B5570 (0x10)).
 * 0x803932E4 fe_rec_leave() (frame 0x18): every text object released (0x80090254 ((s16)h), +4 = -1),
 *   set up = 0, the box (0x800DC720) and sound (0x800B358C) handles released, 0x800B557C, 0x803B6528 = 0.
 * 0x803931C0 fe_rec_page(page) (frame 0x18): 0x803BA804 = page; 0: 0x803930B8, 0x80393004, dialog
 *   flags 0; 1: TRACK >= 0x1D without a note -> 0, the STATS index onto an offered value, 0x80392F28;
 *   snap = 1 (every path).
 * 0x803930B8 fe_rec_pak_counts() (frame 0x18): per controller 0..3 (record 0x80156CF0 + 16 c): no
 *   controller -4, 0x800A1A3C (c) == 0 -1, 0x800A35F8 (c) != 0 -2, 0x80094FC4 (c) != 0 -3, else the number
 *   of list nodes whose controller byte is c.
 * 0x80393004 fe_rec_rows() (leaf): RECORDS / TOTALS rows offered / shown from the shown controller's
 *   note count n: rows 0 / 1 always, row 2 only when n < 1, note rows 3 + k when k < n.
 * 0x80392F28 fe_rec_page_kind() (leaf): page kind from TRACK (< 12: 0, < 20: 1, < 24: 2, < 25: 3, < 29:
 *   4 and 0x803BA860 = TRACK - 25, else 5); TOTALS rows 0x803BA7FC..7FF = 1.
 * 0x803923B0 fe_rec_draw() (frame 0x90): set up only; page 0: 0x803915E8; page 1: the title matrix
 *   (tilt +0x488 by f32 0x803B9440 x dt 0x8002EB94, wrapped), its position follows the cursor row with a
 *   clamped speed (0x803BA7D8: |d| x 60 x scale / 10 within [180, 540] x scale), the TOTALS rows 11 / 12
 *   tilt towards the cursor row (f32 0x803B944C x dt, limit 0x803B9450), follow their target y (speed
 *   0x803BA7DC), their alpha from the y window (0x803B64F4 / 64F8, 255 ramp; hidden rows 0), texts
 *   0x800B24EC / 0x8008D870 / 0x8008E06C, shown (0x8008B0D8) or hidden (0x8008AE8C); the value records
 *   +0x3C0 / +0x400 follow rows 11 / 12; the other records: rows 0x803BA80B.. (2 hidden, 8 shown).
 * 0x803915E8 fe_rec_records_draw() (frame 0x80): a dialog up: the dialog records (+0x440 / +0x4C0 /
 *   +0x540 / +0x580) shown, all others hidden. Else the RECORDS page: as 0x803923B0 over the 11 rows
 *   0x803B5F28.. (x by kind: 11 base, 9 -80, else -120 x scale), the controller row's value record
 *   +0x380, the selected note's record +0x340, then the 2 rows 0x803BA7FB / 7FC hidden.
 *
 * fe10-mutate targets: rec_screen,rec_setup,rec_input,rec_leave,rec_page,rec_counts,rec_rows,rec_kind,rec_draw,rec_rdraw ; funcs: fe_rec_screen,fe_rec_setup,fe_rec_records_input,fe_rec_leave,fe_rec_page,fe_rec_pak_counts,fe_rec_rows,fe_rec_page_kind,fe_rec_draw,fe_rec_records_draw,cyc_val,step_dir,walk,walk_wrap,ident,lang1,text,f2a,alpha_of,hdr_follow,row_follow,tilt_to,ffwd,show,node_ctl,title_block,title_matrix,value_rec,row_text */
#include "runtime/pp_rt.h"
#include <math.h>
#include <string.h>

#define CI(addr, sig, lbl, n, ...) pp_call_i(addr, sig, lbl, n, ##__VA_ARGS__)
#define CV(addr, sig, lbl, n, ...) pp_call_v(addr, sig, lbl, n, ##__VA_ARGS__)
#define A pp_ai
#define F pp_af

#define SETUP   0x803BA7D0u
#define SNAP    0x803BA7D4u
#define VHDR    0x803BA7D8u
#define VROW    0x803BA7DCu
#define ROWSA   0x803BA7E0u
#define ROWSB   0x803BA7F0u
#define TOTA    0x803BA7FCu
#define NOTE    0x803BA800u
#define PAGE    0x803BA804u
#define CURR    0x803BA808u
#define CONF    0x803BA80Cu
#define CURT    0x803BA810u
#define STATI   0x803BA818u
#define NCOUNT  0x803BA830u
#define DLG_A   0x803BA84Du
#define DLG_B   0x803BA850u
#define DLG_C   0x803BA854u
#define TRACK   0x803BA858u
#define KIND    0x803BA880u
#define OBJ     0x803B5F28u
#define OBJ_END 0x803B64E8u
#define CTL     0x803B65A4u
#define DONE    0x803B6528u
#define SCALE   0x803B64E8u
#define ROWH    0x803B64ECu
#define XBASE   0x803B64F0u
#define YTOP    0x803B64F4u
#define YBOT    0x803B64F8u
#define DT      0x8002EB94u
#define PAK     0x8012E6D8u
#define REPEAT  0x80149784u
#define HELD    0x80156944u
#define EDGE    0x8015694Cu
#define IDENT   0x8011418Cu
#define LANG    0x80140BDCu

/* ---- shared pieces ------------------------------------------------------------------------------- */
static void ident(u32 dst) { CI(0x80007C68u, "iii", "memcpy", 3, A(dst), A(IDENT), A(0x24)); }
static s32 lang1(void) { return (s8)(pp_ld_u8(LANG) - 1); }
static u32 text(u32 id, u32 buf)
{
    return CI(0x800B24ECu, "iiiii", "MBOX_FindTexture_Err", 5, A(id), A(buf), A(0), A((u32)lang1()), A(1));
}
/* IDO float -> unsigned (truncate) stored as a byte */
static u8 f2a(f32 v) { return pp_f2i_u8(v); }

/* the alpha of a row at y = f12: hidden outside [top - h, bot + h] (h = row height x scale), a 255
 * ramp over one row height at each edge */
static void alpha_of(u32 s0, f32 f12)
{
    f32 f14 = pp_ld_f32(YTOP);
    f32 f2 = pp_ld_f32(ROWH) * pp_ld_f32(SCALE);
    if (f14 + f2 < f12) { pp_st_u8(s0 + 0x3C, 0); return; }
    f32 f0 = pp_ld_f32(YBOT);
    if (f12 < f0 - f2) { pp_st_u8(s0 + 0x3C, 0); return; }
    if (f14 < f12) { pp_st_u8(s0 + 0x3C, f2a(255.0f - ((f12 - f14) * 255.0f) / f2)); return; }
    if (f12 < f0) { pp_st_u8(s0 + 0x3C, f2a(255.0f - ((f0 - f12) * 255.0f) / f2)); return; }
    pp_st_u8(s0 + 0x3C, 0xFF);
}

/* the speed word spd follows |cur - y| x 60 (x scale: the title, 0x803925E0; not the rows, 0x803928E8 /
 * 0x80391C38) / 10, clamped to [180, 540] x scale (stores as the ROM) */
static f32 ffwd(u32 spd, f32 d, f32 sc, int scl)
{
    f32 f2 = pp_ld_f32(spd);
    f32 f12 = fabsf(d);
    f32 m = scl ? ((f12 * 60.0f) * sc) / 10.0f : (f12 * 60.0f) / 10.0f;
    if (f2 < m) {
        f32 f14 = 540.0f * sc, f0 = 180.0f * sc;
        pp_st_f32(spd, m);
        f2 = pp_ld_f32(spd);
        if (f2 < f14) pp_st_f32(spd, f2); else pp_st_f32(spd, f14);
        f2 = pp_ld_f32(spd);
        if (f0 < f2) pp_st_f32(spd, f2); else pp_st_f32(spd, f0);
        f2 = pp_ld_f32(spd);
    }
    return f2;
}

/* the title record's y (+0x4B4 of 0x803B5F28) moves to cur at the speed 0x803BA7D8 (else: speed = 180 x scale) */
static void hdr_follow(f32 f20, f32 sc)
{
    f32 f18 = pp_ld_f32(OBJ + 0x4B4);
    f32 f2 = ffwd(VHDR, f18 - f20, sc, 1);
    if (f20 + f2 * pp_ld_f32(DT) < f18) { pp_st_f32(OBJ + 0x4B4, f20 + f2 * pp_ld_f32(DT)); return; }
    if (f18 < f20 - f2 * pp_ld_f32(DT)) { pp_st_f32(OBJ + 0x4B4, f20 - f2 * pp_ld_f32(DT)); return; }
    pp_st_f32(VHDR, 180.0f * sc);
}

/* a row's y (+0x34) moves to cur at the speed 0x803BA7DC; returns 1 when it moved */
static int row_follow(u32 s0, f32 f20, f32 sc)
{
    f32 f12 = pp_ld_f32(s0 + 0x34);
    f32 f2 = ffwd(VROW, f12 - f20, sc, 0);
    if (f20 + f2 * pp_ld_f32(DT) < f12) { pp_st_f32(s0 + 0x34, f20 + f2 * pp_ld_f32(DT)); return 1; }
    if (f12 < f20 - f2 * pp_ld_f32(DT)) { pp_st_f32(s0 + 0x34, f20 - f2 * pp_ld_f32(DT)); return 1; }
    return 0;
}

/* the tilt word a moves towards lim (up when up != 0) by step x dt; snap: lim at once */
static void tilt_to(u32 a, int up, f32 lim, f32 step)
{
    f32 f0 = pp_ld_f32(a);
    if (up) {
        if (f0 < lim) { pp_st_f32(a, f0 + step * pp_ld_f32(DT)); f0 = pp_ld_f32(a); }
        if (lim < f0) pp_st_f32(a, lim);
    } else {
        if (lim < f0) { pp_st_f32(a, f0 - step * pp_ld_f32(DT)); f0 = pp_ld_f32(a); }
        if (f0 < lim) pp_st_f32(a, lim);
    }
    if (pp_ld_s32(SNAP) != 0) pp_st_f32(a, lim);
}

/* model shown (0x8008B0D8 (h, 0, 15)) or hidden (0x8008AE8C (h, 1, 15)) */
static void show(u32 h, int on)
{
    if (on) CV(0x8008B0D8u, "iii", "scene_node_show", 3, A(h), A(0), A(15));
    else CV(0x8008AE8Cu, "iii", "scene_node_hide", 3, A(h), A(1), A(15));
}

/* the controller of a note node */
static u32 node_ctl(u32 v0) { return pp_ld_u8(pp_ld_u32(pp_ld_u32(v0 + 8)) + 0x10); }

/* the selected note steps along the list (link +off: +4 prev, +0 next) to the next node of the shown
 * controller; returns the node (0: none, NOTE = 0) */
static u32 walk(u32 off)
{
    u32 a2 = pp_ld_u32(NOTE);
    if (a2 == 0) return 0;
    u32 v0 = pp_ld_u32(a2);
    u32 t = pp_ld_u32(v0 + off);
    for (;;) {
        pp_st_u32(NOTE, t);
        if (t == 0) return 0;
        v0 = pp_ld_u32(t);
        if ((u32)(s32)pp_ld_s8(CTL) == node_ctl(v0)) return t;
        t = pp_ld_u32(v0 + off);
    }
}
/* none found: from the list end (head +8 / tail +0xC) */
static u32 walk_wrap(u32 end, u32 off)
{
    u32 t = pp_ld_u32(PAK + end);
    pp_st_u32(NOTE, t);
    if (t == 0) return 0;
    u32 v0 = pp_ld_u32(t);
    u32 v1 = (u32)(s32)pp_ld_s8(CTL);
    if (v1 == node_ctl(v0)) return t;
    for (;;) {
        t = pp_ld_u32(v0 + off);
        pp_st_u32(NOTE, t);
        if (t == 0) return 0;
        v0 = pp_ld_u32(t);
        if (v1 != node_ctl(v0)) continue;
        return t;
    }
}

/* the repeat word's step: 0x1000 -1, 0x2000 +1, else 0 */
static s32 step_dir(u32 w) { return (w & 0x1000) ? -1 : (s32)(s8)((w & 0x2000) ? 1 : 0); }

/* a word index stepped by d until its byte in tab is set, wrapping 0..12 (neg -> 12) */
static void cyc_val(u32 v1, u32 tab, s32 d)
{
    s32 v0 = pp_ld_s32(v1);
    do {
        s32 t6 = (s32)((u32)v0 + (u32)d);
        pp_st_u32(v1, (u32)t6);
        v0 = t6;
        if (t6 < 0) { pp_st_u32(v1, 12); v0 = 12; }
        if (!(v0 < 13)) { pp_st_u32(v1, 0); v0 = 0; }
    } while (pp_ld_s8(tab + (u32)v0) == 0);
}

/* ---- 0x80392F28 ---------------------------------------------------------------------------------- */
void fe_rec_page_kind(void)
{
    s32 v0 = pp_ld_s8(TRACK);
    if (v0 < 12) pp_st_u32(KIND, 0);
    else if (v0 < 20) pp_st_u32(KIND, 1);
    else if (v0 < 24) pp_st_u32(KIND, 2);
    else if (v0 < 25) pp_st_u32(KIND, 3);
    else if (v0 < 29) { pp_st_u32(KIND, 4); pp_st_u8(0x803BA860u, (u8)(v0 - 0x19)); }
    else pp_st_u32(KIND, 5);
    for (u32 a0 = 0x803BA7FEu, v1 = TOTA; a0 != NOTE - 1 + 1 - 0;) {
        a0++; v1++;
        pp_st_u8(v1 - 1, 1);
        pp_st_u8(a0 - 1, 1);
        if (a0 == NOTE) break;
    }
}

/* ---- 0x80393004 ---------------------------------------------------------------------------------- */
void fe_rec_rows(void)
{
    pp_st_u8(ROWSA, 1);
    pp_st_u8(ROWSB, 1);
    pp_st_u8(ROWSA + 1, 1);
    pp_st_u8(ROWSB + 1, 1);
    pp_st_u8(ROWSA + 2, 0);
    s32 v0 = pp_ld_s32(NCOUNT + 4u * (u32)(s32)pp_ld_s8(CTL));
    pp_st_u8(ROWSB + 2, v0 < 1);
    s32 a3 = (s32)((u32)v0 - 1), t1 = (s32)((u32)v0 - 2), t3 = (s32)((u32)v0 - 3);
    for (s32 v1 = 0; v1 != 8; v1 += 4) {
        u32 a = ROWSA + (u32)v1, b = ROWSB + (u32)v1;
        pp_st_u8(a + 6, v1 < t3);
        pp_st_u8(b + 6, v1 < t3);
        pp_st_u8(a + 5, v1 < t1);
        pp_st_u8(b + 5, v1 < t1);
        pp_st_u8(a + 4, v1 < a3);
        pp_st_u8(b + 4, v1 < a3);
        pp_st_u8(a + 3, v1 < v0);
        pp_st_u8(b + 3, v1 < v0);
    }
}

/* ---- 0x803930B8 ---------------------------------------------------------------------------------- */
void fe_rec_pak_counts(void)
{
    PP_FRAME_ROM(fp, 0x18);
    (void)fp;
    u32 s2 = 0x80156CF0u, s0 = NCOUNT;
    for (u32 s1 = 0; s1 != 4; s1++, s2 += 0x10, s0 += 4) {
        if (pp_ld_s8(s2) == 0) { pp_st_u32(s0, (u32)-4); continue; }
        if (CI(0x800A1A3Cu, "i", "pak_enabled_get", 1, A(s1)) == 0) { pp_st_u32(s0, (u32)-1); continue; }
        if (CI(0x800A35F8u, "i", "pak_state_byte5_get", 1, A(s1)) != 0) { pp_st_u32(s0, (u32)-2); continue; }
        if (CI(0x80094FC4u, "i", "pak_state_byte6_get", 1, A(s1)) != 0) { pp_st_u32(s0, (u32)-3); continue; }
        u32 v0 = pp_ld_u32(PAK + 8);
        pp_st_u32(s0, 0);
        if (v0 != 0) {
            u32 v1 = pp_ld_u32(v0);
            for (;;) {
                if (s1 == node_ctl(v1)) {
                    pp_st_u32(s0, pp_ld_u32(s0) + 1);
                    v1 = pp_ld_u32(v0);
                }
                v0 = pp_ld_u32(v1);
                if (v0 == 0) break;
                v1 = pp_ld_u32(v0);
            }
        }
        if (pp_ld_u32(s0) == 0) pp_st_u32(s0, 0);
    }
}

/* ---- 0x803931C0 ---------------------------------------------------------------------------------- */
void fe_rec_page(s32 a0)
{
    PP_FRAME_ROM(fp, 0x18);
    (void)fp;
    pp_st_u32(PAGE, (u32)a0);
    if (a0 == 0) {
        CV(0x803930B8u, "", "fe_rec_pak_counts", 0);
        CV(0x80393004u, "", "fe_rec_rows", 0);
        pp_st_u8(DLG_A, 0);
        pp_st_u8(DLG_C, 0);
        pp_st_u8(DLG_B, 0);
        pp_st_u8(CONF, 0);
    } else if (a0 == 1) {
        if (pp_ld_u32(NOTE) == 0 && !(pp_ld_s8(TRACK) < 0x1D)) {
            pp_st_u8(TRACK, 0);
            u32 a1 = pp_ld_u32(KIND);
            u32 v1 = STATI + 4u * a1;
            s32 v0 = pp_ld_s32(v1);
            u32 tab = 0x803B6554u + a1 * 13u;
            if (pp_ld_s8(tab + (u32)v0) == 0) {
                do {
                    s32 t6 = v0 + 1;
                    pp_st_u32(v1, (u32)t6);
                    v0 = t6;
                    if (!(t6 < 13)) { pp_st_u32(v1, 0); v0 = 0; }
                } while (pp_ld_s8(tab + (u32)v0) == 0);
            }
        }
        CV(0x80392F28u, "", "fe_rec_page_kind", 0);
    }
    pp_st_u32(SNAP, 1);
}

/* ---- 0x803932E4 ---------------------------------------------------------------------------------- */
void fe_rec_leave(void)
{
    PP_FRAME_ROM(fp, 0x18);
    (void)fp;
    for (u32 s0 = OBJ; s0 != OBJ_END; s0 += 0x40) {
        u32 v0 = pp_ld_u32(s0 + 4);
        if (v0 == 0xFFFFFFFFu) continue;
        CV(0x80090254u, "i", "scene_node_release_one", 1, A((u32)(s32)(s16)v0));
        pp_st_u32(s0 + 4, 0xFFFFFFFFu);
    }
    pp_st_u32(SETUP, 0);
    u32 a0 = pp_ld_u32(0x803B6530u);
    if (a0 != 0) {
        CV(0x800DC720u, "i", "sound_handles_array_clear", 1, A(a0));
        pp_st_u32(0x803B6530u, 0);
    }
    a0 = pp_ld_u32(0x803B652Cu);
    if (a0 != 0) {
        CV(0x800B358Cu, "i", "RemoveBlit", 1, A(a0));
        pp_st_u32(0x803B652Cu, 0);
    }
    CV(0x800B557Cu, "", "ambient_sounds_clear", 0);
    pp_st_u8(DONE, 0);
}

/* ---- 0x80393B3C ---------------------------------------------------------------------------------- */
/* x / y / z of a record +o stored, then each reloaded and multiplied by 1.0f (f20), as the ROM */
static void xyz1(u32 b, f32 x, f32 y, f32 z)
{
    pp_st_f32(b + 4, y);
    f32 r1 = pp_ld_f32(b + 4);
    pp_st_f32(b, x);
    f32 r0 = pp_ld_f32(b);
    pp_st_f32(b + 8, z);
    f32 m0 = r0 * 1.0f;
    f32 r2 = pp_ld_f32(b + 8);
    f32 m1 = r1 * 1.0f;
    pp_st_f32(b, m0);
    f32 m2 = r2 * 1.0f;
    pp_st_f32(b + 4, m1);
    pp_st_f32(b + 8, m2);
}
void fe_rec_setup(void)
{
    PP_FRAME_ROM(fp, 0x58);
    pp_st_u32(CURR, 0);
    pp_st_u32(NOTE, 0);
    CV(0x803931C0u, "i", "fe_rec_page", 1, A(0));
    CV(0x800B8374u, "", "particle_lifetime_set", 0);
    u32 s2 = fp + 0x4C;
    pp_st_u32(s2, pp_ld_u32(0x803B65A8u));
    for (u32 s0 = OBJ; s0 != OBJ_END; s0 += 0x40) {
        if (pp_ld_s32(s0 + 4) != -1) continue;
        u32 s1 = s0 + 0xC;
        ident(s1);
        s32 l = lang1();
        u32 str = CI(0x80092E2Cu, "iiii", "string_copy_format", 4, A(pp_ld_u32(0x803B5EF0u + 4u * pp_ld_u32(s0))), A(0), A((u32)l), A(1));
        u32 v1 = pp_ld_u32(s0);
        u32 a3 = v1 == 0 || v1 == 1 || v1 == 2 || v1 == 7 || v1 == 8 || v1 == 9 || v1 == 10 || v1 == 11 ? 0x42000u : 0;
        u32 h = CI(0x8008E398u, "iiii", "sign_extend_call", 4, A(str), A(s1), A(0xFFFFFFFFu), A(a3));
        pp_st_u32(s0 + 4, h);
        CV(0x8008E06Cu, "ii", "scene_node_color_set", 2, A((u32)(s32)(s16)h), A(s2));
        CV(0x8008AE8Cu, "iii", "scene_node_hide", 3, A(pp_ld_u32(s0 + 4)), A(1), A(15));
        CV(0x8008B0D8u, "iii", "scene_node_show", 3, A(pp_ld_u32(s0 + 4)), A(0), A(15));
    }
    s2 = fp + 0x46;
    pp_st_u32(fp + 0x10, 1);
    u32 v = text(0x803B8C10u, s2);
    CV(0x8008D870u, "iii", "scene_node_tex_set", 3, A((u32)(s32)pp_ld_s16(OBJ + 0x446)), A(v), A(0xFFFFFFFFu));
    ident(0x803B6374u);
    f32 f26 = pp_ld_f32(0x803B9454u);
    CV(0x800B5898u, "fi", "mat3_tilt_x", 2, F(f26), A(0x803B6374u));
    xyz1(OBJ + 0x470, 0.0f, 115.0f, 200.0f);
    pp_st_u32(fp + 0x10, 1);
    v = text(0x803B8C20u, s2);
    CV(0x8008D870u, "iii", "scene_node_tex_set", 3, A((u32)(s32)pp_ld_s16(OBJ + 0x486)), A(v), A(0xFFFFFFFFu));
    pp_st_u32(fp + 0x10, 1);
    v = text(0x803B8C28u, s2);
    CV(0x8008D870u, "iii", "scene_node_tex_set", 3, A((u32)(s32)pp_ld_s16(OBJ + 0x4C6)), A(v), A(0xFFFFFFFFu));
    ident(0x803B63F4u);
    CV(0x800B5898u, "fi", "mat3_tilt_x", 2, F(f26), A(0x803B63F4u));
    f32 f22 = pp_ld_f32(0x803B9458u);
    const f32 f24 = 100.0f;
    f32 f6 = pp_ld_f32(0x803B945Cu);
    pp_st_f32(OBJ + 0x4F4, f22);
    pp_st_f32(OBJ + 0x4F8, f24);
    pp_st_f32(OBJ + 0x4F0, f6);
    CV(0x8008B32Cu, "iif", "mat3_scale", 3, A(0x803B63F4u), A(0x803B63F4u), F(0.5f));
    ident(0x803B6434u);
    CV(0x800B5898u, "fi", "mat3_tilt_x", 2, F(f26), A(0x803B6434u));
    CV(0x800B5940u, "fi", "mat3_turn_z", 2, F(pp_ld_f32(0x803B9460u)), A(0x803B6434u));
    f32 f8 = pp_ld_f32(0x803B9464u);
    pp_st_f32(OBJ + 0x534, f22);
    pp_st_f32(OBJ + 0x538, f24);
    pp_st_f32(OBJ + 0x530, f8);
    pp_st_u32(fp + 0x10, 1);
    v = text(0x803B8C2Cu, s2);
    CV(0x8008D870u, "iii", "scene_node_tex_set", 3, A((u32)(s32)pp_ld_s16(OBJ + 0x546)), A(v), A(0xFFFFFFFFu));
    ident(0x803B6474u);
    CV(0x800B5898u, "fi", "mat3_tilt_x", 2, F(f26), A(0x803B6474u));
    xyz1(OBJ + 0x570, pp_ld_f32(0x803B9468u), f22, f24);
    CV(0x8008B32Cu, "iif", "mat3_scale", 3, A(0x803B6474u), A(0x803B6474u), F(0.5f));
    ident(0x803B64B4u);
    CV(0x800B5898u, "fi", "mat3_tilt_x", 2, F(f26), A(0x803B64B4u));
    xyz1(OBJ + 0x5B0, pp_ld_f32(0x803B946Cu), f22, f24);
    pp_st_u32(SETUP, 1);
    pp_st_u32(SNAP, 1);
    CV(0x800B82C8u, "", "particle_velocity_set", 0);
    pp_st_u32(fp + 0x10, 0xC0);
    pp_st_u32(fp + 0x14, 0);
    pp_st_u32(fp + 0x18, 0);
    pp_st_u32(fp + 0x1C, 0);
    pp_st_u32(0x803B6530u, CI(0x800B3B4Cu, "iiiiiiii", "ui_box_create", 8, A((u32)-0x14), A(0), A((u32)-0xA), A(0xA),
                             A(0xC0), A(0), A(0), A(0)));
    pp_st_u32(0x803B652Cu, CI(0x800B37E8u, "iiii", "NewMultiBlit", 4, A(0), A(0), A(0x803B6504u), A(1)));
    pp_st_u8(DLG_A, 0);
    pp_st_u8(DLG_C, 0);
    pp_st_u8(DLG_B, 0);
    pp_st_u8(CONF, 0);
    pp_st_u8(DONE, 1);
}

/* ---- 0x8039338C ---------------------------------------------------------------------------------- */
void fe_rec_records_input(void)
{
    PP_FRAME_ROM(fp, 0x18);
    (void)fp;
    s32 a0 = pp_ld_s32(CURR);
    s32 a1;
    if (pp_ld_s8(ROWSA + (u32)a0) == 0) {
        pp_st_u8(CONF, 0);
        do {
            s32 t8 = (s32)((u32)a0 - 1);
            pp_st_u32(CURR, (u32)t8);
            a0 = t8;
            if (t8 < 0) { pp_st_u32(CURR, 10); a0 = 10; }
            if (!(a0 < 3) && a0 < 11) {
                a1 = pp_ld_s8(ROWSA + (u32)a0);
                if (a1 == 1) {
                    if (walk(4) == 0) pp_st_u32(NOTE, pp_ld_u32(PAK + 0xC));
                    continue;
                }
            }
            a1 = pp_ld_s8(ROWSA + (u32)a0);
            pp_st_u32(NOTE, 0);
        } while (a1 == 0);
    }
    if (pp_ld_s8(DLG_C) == 1) goto L38C0;
    if (pp_ld_s8(DLG_A) == 1) {
        u32 w = pp_ld_u32(REPEAT);
        if (w & 0x3000) {
            CV(0x800B5F88u, "i", "audio_doppler", 1, A(w));
            pp_st_u8(DLG_B, pp_ld_s8(DLG_B) == 0);
        }
        goto L38C0;
    }
    if (a0 == 1 && (pp_ld_u32(HELD) & 0x3000)) {
        u32 w = pp_ld_u32(REPEAT);
        if (w & 0x1000) {
            CV(0x800B5F88u, "i", "audio_doppler", 1, A(w));
            pp_st_u8(CTL, (u8)(pp_ld_s8(CTL) - 1));
            if (pp_ld_s8(CTL) < 0) pp_st_u8(CTL, 3);
        } else if (w & 0x2000) {
            CV(0x800B5F88u, "i", "audio_doppler", 1, A(w));
            pp_st_u8(CTL, (u8)(pp_ld_s8(CTL) + 1));
            if (!(pp_ld_s8(CTL) < 4)) pp_st_u8(CTL, 0);
        }
        CV(0x80393004u, "", "fe_rec_rows", 0);
        pp_st_u32(SNAP, 1);
        goto L38C0;
    }
    if (!(a0 < 3) && a0 < 12 && (pp_ld_u32(HELD) & 0x3000)) {
        if (pp_ld_u32(EDGE) & 0x3000) {
            CV(0x800B5F88u, "i", "audio_doppler", 1, A(pp_ld_u32(REPEAT)));
            pp_st_u8(CONF, pp_ld_s8(CONF) == 0);
        }
        goto L38C0;
    }
    {
        u32 w = pp_ld_u32(REPEAT);
        if (w & 0x400) {
            CV(0x800B5F4Cu, "i", "audio_distance_atten", 1, A(w));
            pp_st_u8(CONF, 0);
            a0 = pp_ld_s32(CURR);
            do {
                if (a0 == 3 && pp_ld_s8(ROWSA + (u32)a0) == 1) {
                    if (walk(4) != 0) goto L38C0;
                }
                s32 t7 = (s32)((u32)a0 - 1);
                pp_st_u32(CURR, (u32)t7);
                a0 = t7;
                if (t7 < 0) { pp_st_u32(CURR, 10); a0 = 10; }
                if (!(a0 < 3) && a0 < 11) {
                    a1 = pp_ld_s8(ROWSA + (u32)a0);
                    if (a1 == 1) {
                        if (walk(4) == 0) walk_wrap(0xC, 4);
                        continue;
                    }
                }
                pp_st_u32(NOTE, 0);
                a1 = pp_ld_s8(ROWSA + (u32)a0);
            } while (a1 == 0);
        } else if (w & 0x800) {
            CV(0x800B5F4Cu, "i", "audio_distance_atten", 1, A(w));
            pp_st_u8(CONF, 0);
            a0 = pp_ld_s32(CURR);
            do {
                if (a0 == 10 && pp_ld_s8(ROWSA + (u32)a0) == 1) {
                    if (walk(0) != 0) goto L38C0;
                }
                s32 t8 = (s32)((u32)a0 + 1);
                pp_st_u32(CURR, (u32)t8);
                a0 = t8;
                if (!(t8 < 11)) { pp_st_u32(CURR, 0); a0 = 0; }
                if (!(a0 < 3) && a0 < 11) {
                    a1 = pp_ld_s8(ROWSA + (u32)a0);
                    if (a1 == 1) {
                        if (walk(0) == 0) walk_wrap(8, 0);
                        continue;
                    }
                }
                pp_st_u32(NOTE, 0);
                a1 = pp_ld_s8(ROWSA + (u32)a0);
            } while (a1 == 0);
        }
    }
L38C0:;
    u32 e = pp_ld_u32(EDGE);
    if (e & 2) {
        if (pp_ld_s8(CONF) == 1) {
            CV(0x800B5FC4u, "i", "resource_type_select", 1, A(e));
            if (pp_ld_s8(DLG_C) == 1) { pp_st_u8(DLG_C, 0); return; }
            if (pp_ld_s8(DLG_A) == 1) {
                if (pp_ld_s8(DLG_B) == 1) {
                    u32 a2 = pp_ld_u32(NOTE);
                    if (a2 != 0) {
                        if (CI(0x800CD544u, "i", "menu_confirm_dialog", 1, A(a2)) != 0) pp_st_u8(DLG_C, 1);
                    } else {
                        for (u32 s0 = 0x80146150u; s0 != 0x80146160u; s0 += 4)
                            CI(0x800CD544u, "i", "menu_confirm_dialog", 1, A(s0));
                        pp_st_u8(DLG_C, 1);
                    }
                }
                pp_st_u8(DLG_A, 0);
                return;
            }
            u32 a2 = pp_ld_u32(NOTE);
            if (a2 != 0) CI(0x800BE6A4u, "ii", "text_strcpy", 2, A(0x803BA840u), A(pp_ld_u32(a2) + 0x14));
            else CI(0x800BE6A4u, "ii", "text_strcpy", 2, A(0x803BA840u), A(pp_ld_u32(pp_ld_u32(0x8017A4E4u) + 0x2C4)));
            pp_st_u8(DLG_A, 1);
            pp_st_u8(DLG_B, 0);
            return;
        }
        a0 = pp_ld_s32(CURR);
        if (a0 != 0 && (a0 < 3 || !(a0 < 11))) return;
        CV(0x800B5FC4u, "i", "resource_type_select", 1, A(e));
        u32 a2 = pp_ld_u32(NOTE);
        if (a2 != 0) {
            if (CI(0x800CCEFCu, "i", "profile_load", 1, A(a2)) == 0) return;
            CV(0x800A3424u, "ii", "pak_file_active_set", 2, A(pp_ld_u32(pp_ld_u32(pp_ld_u32(NOTE)) + 8)), A(1));
            CV(0x803931C0u, "i", "fe_rec_page", 1, A(1));
            return;
        }
        CV(0x800C9404u, "", "records_tables_clear", 0);
        for (u32 s0 = 0x80146150u; s0 != 0x80146160u; s0 += 4) {
            CV(0x800F769Cu, "i", "stats_totals_accumulate", 1, A(s0));
            CV(0x800C734Cu, "i", "records_merge_player", 1, A(s0));
        }
        u32 s0 = pp_ld_u32(PAK + 8);
        while (s0 != 0) {
            if (pp_ld_u32(pp_ld_u32(s0) + 0x2C) != 0) {
                CV(0x800F769Cu, "i", "stats_totals_accumulate", 1, A(s0));
                CV(0x800C734Cu, "i", "records_merge_player", 1, A(s0));
            } else {
                if (CI(0x800CCEFCu, "i", "profile_load", 1, A(s0)) == 0) return;
                CV(0x800F769Cu, "i", "stats_totals_accumulate", 1, A(s0));
                CV(0x800C734Cu, "i", "records_merge_player", 1, A(s0));
                CV(0x800C7308u, "i", "object_render_cleanup", 1, A(s0));
            }
            s0 = pp_ld_u32(pp_ld_u32(s0));
        }
        CV(0x803931C0u, "i", "fe_rec_page", 1, A(1));
        return;
    }
    if (e & 5) {
        CV(0x800B5FC4u, "i", "resource_type_select", 1, A(e));
        if (pp_ld_s8(DLG_C) == 1) { pp_st_u8(DLG_C, 0); return; }
        if (pp_ld_s8(DLG_A) == 1) { pp_st_u8(DLG_A, 0); return; }
        CV(0x803932E4u, "", "fe_rec_leave", 0);
        CV(0x800B5570u, "i", "set_next_game_state", 1, A(0x10));
    }
}

/* ---- 0x80394058 ---------------------------------------------------------------------------------- */
void fe_rec_screen(void)
{
    PP_FRAME_ROM(fp, 0x80);
    (void)fp;
    if (pp_ld_s8(DONE) == 0) CV(0x80393B3Cu, "", "fe_rec_setup", 0);
    CV(0x803930B8u, "", "fe_rec_pak_counts", 0);
    CV(0x80393004u, "", "fe_rec_rows", 0);
    if (!(pp_ld_s32(NCOUNT + 4u * (u32)(s32)pp_ld_s8(CTL)) > 0)) {
        if (pp_ld_u32(NOTE) != 0) CV(0x803931C0u, "i", "fe_rec_page", 1, A(0));
        pp_st_u32(NOTE, 0);
    }
    if (pp_ld_s8(0x80157244u) != 0) {
        CV(0x803932E4u, "", "fe_rec_leave", 0);
        CV(0x800B5570u, "i", "set_next_game_state", 1, A(0x10));
        goto end;
    }
    {
        u32 v0 = pp_ld_u32(PAGE);
        if (v0 == 0) { CV(0x8039338Cu, "", "fe_rec_records_input", 0); goto end; }
        if (v0 != 1) goto end;
    }
    if (pp_ld_u32(HELD) & 0x3000) {
        u32 t0 = pp_ld_u32(REPEAT);
        if (pp_ld_u32(CURT) == 0) {
            s32 a1 = step_dir(t0);
            if (a1 == 0) goto tail;
            CV(0x800B5F88u, "i", "audio_doppler", 1, A(t0));
            u32 a2 = pp_ld_u32(NOTE);
            s32 v0 = pp_ld_s8(TRACK);
            do {
                pp_st_u8(TRACK, (u8)(v0 + a1));
                v0 = pp_ld_s8(TRACK);
                if (v0 < 0) {
                    pp_st_u8(TRACK, a2 == 0 ? 0x1C : 0x1D);
                    v0 = pp_ld_s8(TRACK);
                }
                s32 lim = a2 == 0 ? 0x1C : 0x1D;
                if (lim < v0) { pp_st_u8(TRACK, 0); v0 = pp_ld_s8(TRACK); }
            } while (pp_ld_s8(0x803B6534u + (u32)v0) == 0);
            CV(0x80392F28u, "", "fe_rec_page_kind", 0);
        } else {
            s32 a2 = step_dir(t0);
            if (a2 == 0) goto tail;
            CV(0x800B5F88u, "i", "audio_doppler", 1, A(t0));
            u32 k = pp_ld_u32(KIND);
            cyc_val(STATI + 4u * k, 0x803B6554u + k * 13u, a2);
            CV(0x80392F28u, "", "fe_rec_page_kind", 0);
        }
    } else {
        u32 t0 = pp_ld_u32(REPEAT);
        if (t0 & 0x400) {
            CV(0x800B5F4Cu, "i", "audio_distance_atten", 1, A(t0));
            s32 a0 = pp_ld_s32(CURT);
            do {
                s32 t6 = (s32)((u32)a0 - 1);
                pp_st_u32(CURT, (u32)t6);
                a0 = t6;
                if (t6 < 0) { pp_st_u32(CURT, 1); a0 = 1; }
            } while (pp_ld_s8(TOTA + (u32)a0) == 0);
        } else if (t0 & 0x800) {
            CV(0x800B5F4Cu, "i", "audio_distance_atten", 1, A(t0));
            s32 a0 = pp_ld_s32(CURT);
            do {
                s32 t6 = (s32)((u32)a0 + 1);
                pp_st_u32(CURT, (u32)t6);
                a0 = t6;
                if (!(t6 < 2)) { pp_st_u32(CURT, 0); a0 = 0; }
            } while (pp_ld_s8(TOTA + (u32)a0) == 0);
        }
    }
tail:;
    {
        u32 t0 = pp_ld_u32(KIND);
        u32 v1 = STATI + 4u * t0;
        s32 v0 = pp_ld_s32(v1);
        u32 a1 = 0x803B6554u + 13u * t0;
        s32 a0 = pp_ld_s32(CURT);
        s32 t8 = pp_ld_s8(a1 + (u32)v0);
        s32 t1 = pp_ld_s8(TOTA + (u32)a0);
        if (t8 == 0) {
            do {
                s32 t7 = v0 + 1;
                pp_st_u32(v1, (u32)t7);
                v0 = t7;
                if (!(t7 < 13)) { pp_st_u32(v1, 0); v0 = 0; }
            } while (pp_ld_s8(a1 + (u32)v0) == 0);
        }
        if (t1 == 0) {
            do {
                s32 t = (s32)((u32)a0 - 1);
                pp_st_u32(CURT, (u32)t);
                a0 = t;
                if (t < 0) { pp_st_u32(CURT, 1); a0 = 1; }
            } while (pp_ld_s8(TOTA + (u32)a0) == 0);
        }
    }
    {
        u32 e = pp_ld_u32(EDGE);
        if (e & 7) {
            CV(0x800B5FC4u, "i", "resource_type_select", 1, A(e));
            CV(0x803931C0u, "i", "fe_rec_page", 1, A(0));
            u32 a2 = pp_ld_u32(NOTE);
            if (a2 != 0) {
                CV(0x800A3424u, "ii", "pak_file_active_set", 2, A(pp_ld_u32(pp_ld_u32(a2) + 8)), A(0));
                CV(0x800C7308u, "i", "object_render_cleanup", 1, A(pp_ld_u32(NOTE)));
            }
        }
    }
end:
    CV(0x803923B0u, "", "fe_rec_draw", 0);
}

/* ---- 0x803923B0 / 0x803915E8 common: the title matrix ------------------------------------------- */
/* returns f26 / f24 (the title y) and the f22 count (as float) through pointers */
static void title_block(u32 cnt_base, u32 nrows, u32 cur_addr, u32 vec, u32 tilt_c, f32 *ytop, f32 *fcount)
{
    s32 a1 = 0, a0 = 0;
    u32 v1 = cnt_base;
    for (s32 v0 = 0; v0 != (s32)nrows; v0++, v1++) {
        if (pp_ld_s8(v1) == 0) continue;
        a1++;
        if (v0 < pp_ld_s32(cur_addr)) a0++;
    }
    f32 f2 = (f32)(a1 - 1);
    f32 f14 = pp_ld_f32(YTOP), f4 = pp_ld_f32(YBOT), f12 = pp_ld_f32(ROWH);
    f32 f8 = f2 * f12, f16 = pp_ld_f32(SCALE);
    f32 f0 = f14 - f4;
    f32 f10 = f8 * f16;
    f32 f22, y;
    if (f0 < f10) { f22 = (f32)a0; y = f14 - (f22 * f0) / f2; }
    else { f22 = (f32)a0; y = f14 - (f22 * f12) * f16; }
    CI(0x80007C68u, "iii", "memcpy", 3, A(vec), A(0x803B63D8u), A(0xC));
    f2 = pp_ld_f32(tilt_c);
    f32 f10b = pp_ld_f32(DT);
    f32 t = pp_ld_f32(OBJ + 0x488) + f2 * f10b;
    pp_st_f32(OBJ + 0x488, t);
    f0 = pp_ld_f32(OBJ + 0x488);
    if (f2 < f0) pp_st_f32(OBJ + 0x488, f0 - f2);
    ident(0x803B63B4u);
    f0 = pp_ld_f32(0x803B6500u);
    f32 f2b = pp_ld_f32(0x803B64FCu);
    f32 x0 = pp_ld_f32(XBASE) * f0;
    f16 = pp_ld_f32(SCALE);
    pp_st_f32(OBJ + 0x4B8, f0);
    f32 m = -165.0f * f16;
    f32 yy = y * f0;
    pp_st_f32(OBJ + 0x4B0, x0 / f2b + m);
    pp_st_f32(OBJ + 0x4B4, yy / f2b);
    *ytop = y;
    *fcount = f22;
}

/* the title's matrix after the follow: 0x800B5940 (tilt), 0x800B5898 (c1), 0x8008B32C (scale x c2) */
static f32 title_matrix(u32 c1, u32 c2)
{
    CV(0x800B5940u, "fi", "mat3_turn_z", 2, F(pp_ld_f32(OBJ + 0x488)), A(0x803B63B4u));
    f32 f = pp_ld_f32(c1);
    CV(0x800B5898u, "fi", "mat3_tilt_x", 2, F(f), A(0x803B63B4u));
    f32 a2 = pp_ld_f32(SCALE) * pp_ld_f32(c2);
    CV(0x8008B32Cu, "iif", "mat3_scale", 3, A(0x803B63B4u), A(0x803B63B4u), F(a2));
    return f;
}

/* a value record r (+0x...) placed next to row s0 at x off x scale: matrix, text, colour, shown */
static void value_rec(u32 fp, u32 col, u32 s0, u32 r, u32 mtx, f32 xoff, f32 lim, u32 s2, u32 showb)
{
    f32 f16 = pp_ld_f32(SCALE);
    pp_st_f32(r + 0x30, xoff * f16 + pp_ld_f32(XBASE));
    pp_st_f32(r + 0x34, pp_ld_f32(s0 + 0x34));
    pp_st_f32(r + 0x38, pp_ld_f32(s0 + 0x38));
    pp_st_f32(r + 8, pp_ld_f32(s0 + 8));
    CV(0x8008B32Cu, "iif", "mat3_scale", 3, A(IDENT), A(mtx), F(f16));
    CV(0x800B5898u, "fi", "mat3_tilt_x", 2, F(pp_ld_f32(r + 8) - lim), A(mtx));
    CV(0x8008D870u, "iii", "scene_node_tex_set", 3, A((u32)(s32)pp_ld_s16(r + 6)), A(s2), A(0xFFFFFFFFu));
    u8 al = pp_ld_u8(s0 + 0x3C);
    u32 a0 = (u32)(s32)pp_ld_s16(r + 6);
    pp_st_u8(r + 0x3C, al);
    CV(0x8008E06Cu, "ii", "scene_node_color_set", 2, A(a0), A(fp + col));
    show(pp_ld_u32(r + 4), pp_ld_s8(showb) != 0 && pp_ld_u8(s0 + 0x3C) != 0);
}

/* one row's texts / colour / visibility (alpha into the colour word's low byte at fp + col + 3) */
static u32 row_text(u32 fp, u32 col, u32 buf, u32 s0, f32 lim, u32 id_hi, u32 id_lo, u32 shownb)
{
    u32 s2 = lim < pp_ld_f32(s0 + 8) ? text(id_hi, buf) : text(id_lo, buf);
    CV(0x8008D870u, "iii", "scene_node_tex_set", 3, A((u32)(s32)pp_ld_s16(s0 + 6)), A(s2), A(0xFFFFFFFFu));
    alpha_of(s0, pp_ld_f32(s0 + 0x34));
    if (pp_ld_s8(shownb) == 0) pp_st_u8(s0 + 0x3C, 0);
    u8 al = pp_ld_u8(s0 + 0x3C);
    u32 a0 = (u32)(s32)pp_ld_s16(s0 + 6);
    pp_st_u8(fp + col + 3, al);
    CV(0x8008E06Cu, "ii", "scene_node_color_set", 2, A(a0), A(fp + col));
    show(pp_ld_u32(s0 + 4), pp_ld_s8(shownb) != 0 && pp_ld_u8(s0 + 0x3C) != 0);
    return s2;
}

/* ---- 0x803923B0 ---------------------------------------------------------------------------------- */
void fe_rec_draw(void)
{
    PP_FRAME_ROM(fp, 0x90);
    if (pp_ld_u32(SETUP) == 0) return;
    u32 v0 = pp_ld_u32(PAGE);
    if (v0 == 0) { CV(0x803915E8u, "", "fe_rec_records_draw", 0); return; }
    if (v0 != 1) return;
    pp_st_u8(fp + 0x5B, 1);
    pp_st_u32(fp + 0x4C, pp_ld_u32(0x803B65B0u));
    f32 f26, f22;
    title_block(0x803BA7FEu, 2, CURT, fp + 0x6C, 0x803B9440u, &f26, &f22);
    if (pp_ld_u32(SNAP) == 0) hdr_follow(pp_ld_f32(fp + 0x70), pp_ld_f32(SCALE));
    f32 f24 = title_matrix(0x803B9444u, 0x803B9448u);
    f32 f28 = (f22 * pp_ld_f32(ROWH)) * pp_ld_f32(SCALE) + f26;
    u32 s0 = OBJ;
    do {
        CV(0x8008AE8Cu, "iii", "scene_node_hide", 3, A(pp_ld_u32(s0 + 4)), A(1), A(15));
        s0 += 0x40;
    } while (s0 < 0x803B61E8u);
    f32 f30 = pp_ld_f32(0x803B944Cu);
    f32 lim = pp_ld_f32(0x803B9450u);
    u32 s7 = 0x803B61F4u, s3 = 0x803BA809u, src = 0x803B6218u;
    s0 = 0x803B61E8u;
    for (s32 s5 = 11; s5 != 13; s5++, s0 += 0x40, s7 += 0x40, src += 0x40, s3++) {
        s32 cur = pp_ld_s32(CURT);
        tilt_to(s0 + 8, s5 == cur + 11, s5 == cur + 11 ? lim : 0.0f, f30);
        CI(0x80007C68u, "iii", "memcpy", 3, A(fp + 0x6C), A(src), A(0xC));
        f32 f16 = pp_ld_f32(SCALE);
        pp_st_f32(s0 + 0x34, f28);
        pp_st_f32(s0 + 0x30, -140.0f * f16 + pp_ld_f32(XBASE));
        pp_st_f32(s0 + 0x38, pp_ld_f32(0x803B64FCu));
        if (pp_ld_u32(SNAP) == 0 && row_follow(s0, pp_ld_f32(fp + 0x70), f16)) pp_st_u8(fp + 0x5B, 0);
        CV(0x8008B32Cu, "iif", "mat3_scale", 3, A(IDENT), A(s7), F(f16));
        CV(0x800B5898u, "fi", "mat3_tilt_x", 2, F(pp_ld_f32(s0 + 8) - f24), A(s7));
        u32 s2 = row_text(fp, 0x4C, fp + 0x52, s0, f24, 0x803B8C60u, 0x803B8C70u, s3 - 0xB);
        if (s5 == 11) value_rec(fp, 0x4C, s0, OBJ + 0x3C0, 0x803B62F4u, 100.0f, f24, s2, s3);
        else if (s5 == 12) value_rec(fp, 0x4C, s0, OBJ + 0x400, 0x803B6334u, 100.0f, f24, s2, s3 - 0xB);  /* ROM 0x80392E14 lb -0xB(s3); row 11 reads 0(s3) */
        if (pp_ld_s8(s3 - 0xB) == 1) f28 = f28 - pp_ld_f32(ROWH) * pp_ld_f32(SCALE);
    }
    if (s3 < 0x803BA815u) {
        do {
            show(pp_ld_u32(s0 + 4), !(s3 < 0x803BA80Du));
            s3++;
            s0 += 0x40;
        } while (s3 < 0x803BA815u);
    }
    if (pp_ld_s8(fp + 0x5B) == 1) pp_st_f32(VROW, 0.0f);
    pp_st_u32(SNAP, 0);
}

/* ---- 0x803915E8 ---------------------------------------------------------------------------------- */
void fe_rec_records_draw(void)
{
    PP_FRAME_ROM(fp, 0x80);
    s32 t7 = pp_ld_s8(DLG_A);
    pp_st_u8(fp + 0x53, 1);
    pp_st_u32(fp + 0x44, pp_ld_u32(0x803B65ACu));
    if (t7 == 1 || pp_ld_s8(DLG_C) == 1) {
        for (u32 s0 = OBJ; s0 != OBJ_END; s0 += 0x40)
            show(pp_ld_u32(s0 + 4), s0 == 0x803B6368u || s0 == 0x803B63E8u || s0 == 0x803B6468u || s0 == 0x803B64A8u);
        return;
    }
    for (u32 s0 = OBJ; s0 != OBJ_END; s0 += 0x40) {
        int ld = (!(s0 < 0x803B6228u) && s0 < 0x803B6268u) || s0 == 0x803B62E8u || s0 == 0x803B6328u;
        show(pp_ld_u32(s0 + 4), !ld);
    }
    f32 f24, f22;
    title_block(ROWSB, 11, CURR, fp + 0x64, 0x803B942Cu, &f24, &f22);
    if (pp_ld_u32(SNAP) == 0) hdr_follow(pp_ld_f32(fp + 0x68), pp_ld_f32(SCALE));
    f32 f26 = title_matrix(0x803B9430u, 0x803B9434u);
    f32 f28 = pp_ld_f32(0x803B9438u);
    f32 f30 = (f22 * pp_ld_f32(ROWH)) * pp_ld_f32(SCALE) + f24;
    f32 lim = pp_ld_f32(0x803B943Cu);
    u32 s0 = OBJ, s3 = ROWSB;
    const u32 s1 = OBJ;
    for (s32 s6 = 0; s6 != 11; s6++, s0 += 0x40, s3++) {
        int up = s6 == pp_ld_s32(CURR) && pp_ld_s8(CONF) == 0;
        tilt_to(s0 + 8, up, up ? lim : 0.0f, f28);
        CI(0x80007C68u, "iii", "memcpy", 3, A(fp + 0x64), A(s0 + 0x30), A(0xC));
        u32 v1 = pp_ld_u32(s0);
        f32 f18 = pp_ld_f32(SCALE);
        f32 xo = v1 == 11 ? 0.0f : v1 == 9 ? -80.0f : -120.0f;
        pp_st_f32(s0 + 0x30, xo * f18 + pp_ld_f32(XBASE));
        pp_st_f32(s0 + 0x34, f30);
        pp_st_f32(s0 + 0x38, pp_ld_f32(0x803B64FCu));
        if (pp_ld_u32(SNAP) == 0 && row_follow(s0, pp_ld_f32(fp + 0x68), f18)) pp_st_u8(fp + 0x53, 0);
        CV(0x8008B32Cu, "iif", "mat3_scale", 3, A(IDENT), A(s0 + 0xC), F(f18));
        CV(0x800B5898u, "fi", "mat3_tilt_x", 2, F(pp_ld_f32(s0 + 8) - f26), A(s0 + 0xC));
        u32 s2 = row_text(fp, 0x44, fp + 0x4A, s0, f26, 0x803B8C30u, 0x803B8C40u, s3);
        if (s6 == 1) {
            value_rec(fp, 0x44, s0, s1 + 0x380, 0x803B62B4u, 160.0f, f26, s2, s3);
        } else {
            s32 v0 = pp_ld_s32(CURR);
            if (v0 < 3 || !(v0 < 11)) {
                pp_st_f32(s1 + 0x348, 0.0f);
                CV(0x8008AE8Cu, "iii", "scene_node_hide", 3, A(pp_ld_u32(s1 + 0x344)), A(1), A(15));
            } else if (s6 == v0) {
                f18 = pp_ld_f32(SCALE);
                pp_st_f32(s1 + 0x370, 120.0f * f18 + pp_ld_f32(XBASE));
                pp_st_f32(s1 + 0x374, pp_ld_f32(s0 + 0x34));
                pp_st_f32(s1 + 0x378, pp_ld_f32(s0 + 0x38));
                int c = pp_ld_s8(CONF) != 0;
                tilt_to(s1 + 0x348, c, c ? lim : 0.0f, f28);
                CV(0x8008B32Cu, "iif", "mat3_scale", 3, A(IDENT), A(0x803B6274u), F(f18));
                CV(0x800B5898u, "fi", "mat3_tilt_x", 2, F(pp_ld_f32(s1 + 0x348) - f26), A(0x803B6274u));
                s2 = f26 < pp_ld_f32(s1 + 0x348) ? text(0x803B8C48u, fp + 0x4A) : text(0x803B8C58u, fp + 0x4A);
                CV(0x8008D870u, "iii", "scene_node_tex_set", 3, A((u32)(s32)pp_ld_s16(s1 + 0x346)), A(s2), A(0xFFFFFFFFu));
                u8 al = pp_ld_u8(s0 + 0x3C);
                u32 a0 = (u32)(s32)pp_ld_s16(s1 + 0x346);
                pp_st_u8(s1 + 0x37C, al);
                CV(0x8008E06Cu, "ii", "scene_node_color_set", 2, A(a0), A(fp + 0x44));
                show(pp_ld_u32(s1 + 0x344), pp_ld_s8(s3) != 0 && pp_ld_u8(s1 + 0x37C) != 0);
            }
        }
        if (pp_ld_s8(s3) == 1) f30 = f30 - pp_ld_f32(ROWH) * pp_ld_f32(SCALE);
    }
    if (s3 < 0x803BA7FDu) {
        do {
            CV(0x8008AE8Cu, "iii", "scene_node_hide", 3, A(pp_ld_u32(s0 + 4)), A(1), A(15));
            s3++;
            s0 += 0x40;
        } while (s3 < 0x803BA7FDu);
    }
    if (pp_ld_s8(fp + 0x53) == 1) pp_st_f32(VROW, 0.0f);
    pp_st_u32(SNAP, 0);
}

/* ---- registration ------------------------------------------------------------------------------- */
#define RET0 PPRet r; memset(&r, 0, sizeof r)
static PPRet t_screen(const PPArg *a) { RET0; (void)a; fe_rec_screen(); return r; }
static PPRet t_setup(const PPArg *a) { RET0; (void)a; fe_rec_setup(); return r; }
static PPRet t_input(const PPArg *a) { RET0; (void)a; fe_rec_records_input(); return r; }
static PPRet t_leave(const PPArg *a) { RET0; (void)a; fe_rec_leave(); return r; }
static PPRet t_page(const PPArg *a) { RET0; fe_rec_page((s32)a[0].v.i); return r; }
static PPRet t_counts(const PPArg *a) { RET0; (void)a; fe_rec_pak_counts(); return r; }
static PPRet t_rows(const PPArg *a) { RET0; (void)a; fe_rec_rows(); return r; }
static PPRet t_kind(const PPArg *a) { RET0; (void)a; fe_rec_page_kind(); return r; }
static PPRet t_draw(const PPArg *a) { RET0; (void)a; fe_rec_draw(); return r; }
static PPRet t_rdraw(const PPArg *a) { RET0; (void)a; fe_rec_records_draw(); return r; }
static const PPPortInfo e_screen = { "fe_rec_screen", 0x80394058u, "", 'v', 32, t_screen, 'A' };
static const PPPortInfo e_setup = { "fe_rec_setup", 0x80393B3Cu, "", 'v', 32, t_setup, 'A' };
static const PPPortInfo e_input = { "fe_rec_records_input", 0x8039338Cu, "", 'v', 32, t_input, 'A' };
static const PPPortInfo e_leave = { "fe_rec_leave", 0x803932E4u, "", 'v', 32, t_leave, 'A' };
static const PPPortInfo e_page = { "fe_rec_page", 0x803931C0u, "i", 'v', 32, t_page, 'A' };
static const PPPortInfo e_counts = { "fe_rec_pak_counts", 0x803930B8u, "", 'v', 32, t_counts, 'A' };
static const PPPortInfo e_rows = { "fe_rec_rows", 0x80393004u, "", 'v', 32, t_rows, 'A' };
static const PPPortInfo e_kind = { "fe_rec_page_kind", 0x80392F28u, "", 'v', 32, t_kind, 'A' };
static const PPPortInfo e_draw = { "fe_rec_draw", 0x803923B0u, "", 'v', 32, t_draw, 'A' };
static const PPPortInfo e_rdraw = { "fe_rec_records_draw", 0x803915E8u, "", 'v', 32, t_rdraw, 'A' };
const PPPortInfo *const fe10_ptrec_entries[] = { &e_screen, &e_setup, &e_input, &e_leave, &e_page, &e_counts, &e_rows,
                                                 &e_kind, &e_draw, &e_rdraw, NULL };
/* the oracle-validated subset registered in production: batch 15 lane L (docs/106 sec. 5) 0x80393B3C fe_rec_setup,
 * 0x80393004 fe_rec_rows; batch 15 drafts (docs/104) the other eight (V3) */
const PPPortInfo *const fe10_ptrec_validated[] = { &e_setup, &e_rows, &e_screen, &e_input, &e_leave, &e_page, &e_counts,
                                                   &e_kind, &e_draw, &e_rdraw, NULL };

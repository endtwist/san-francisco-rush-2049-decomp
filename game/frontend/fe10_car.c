/* game/frontend/fe10_car.c — front-end overlay (image A) car-select screen
 * handler (front-end state 0x100), hand-ported 1:1 from the ROM disassembly
 * (tools/playable/mdis.py 0x803A1EAC fn --dump game/frontend/fixtures/car.bin.gz),
 * lane fe10 (docs/076). Every ROM store and call is kept, in ROM order; every
 * value is read from the mirror (no ROM data compiled in). Callees that are
 * separate ROM functions (overlay statics included) are called through
 * pp_call; the statics with a non-o32 interface get their register inputs as
 * arguments (oracle IPA maps: 0x8039E3BC = t4, 0x8039E200 = s1, s2,
 * 0x8039D6A4 = fp).
 *
 * Data (overlay .data/.bss, read from the mirror; p = player 0..3):
 *   0x803B28A8  s8  screen set up (0 -> set-up 0x803A0FD8)
 *   0x803B28B0  s16 [p] value of row kind 15 (0..10)
 *   0x803B28B8  s32 [p] cursor row               0x803BA038 s32 [p] first visible row
 *   0x803BA050  s32 [p] row count                0x803BA060 s32 [p][19] row kind (stride 0x4C)
 *   0x803B3030  12-byte vector (copied to the frame, sp + 0xD0)
 *   0x803B9740  jump table of the 19 row kinds
 *   0x803B978C / 0x803B9790 / 0x803B9794 f32 step / low / high of row kind 13;
 *   0x803B9798 / 0x803B979C f32 step / low of row kind 14
 *   0x803B9BA0  s32 [p] (= 1 after a car change)
 *   0x803B9FC0  u32 [p] box handle (0x800B39BC); 0x803B9FC4.. [k] the extra boxes (mode 2)
 *   0x803B9FD0  s8  [p] car                     0x803B9FD4 s8 [p] car-list index
 *   0x803B9FD8  s8  [p][13] car list            0x803BA020 s16 [p] car-list length
 *   0x803BA00C  s8  extra slot count (mode 2)   0x803BA010 u32 slot table base
 *   0x803BA018  s16 [p] car shown (-1 none)     0x803BA028 s8 [p] player confirmed
 *   0x803BA02C  s8  every player confirmed      0x803BA030 s32 frames since the last change
 *   0x803BA048  s8  [p] input armed             0x803BA04C s8 [p] (d = 0 still steps)
 *   0x803BA1D0  u32 [p] sound handle of row kind 12
 *   0x803AF980  u32, 0x803AF9A8 + 0x9B0..0x9B8 f32 x, y, z (mode-2 boxes)
 *   0x803B857C / 0x803B8590 / 0x803B85A0 text (0x800B3FA4)
 * Globals: 0x801174B4 game state, 0x801174BC state at entry, 0x80156994 s8
 * attract, 0x80152570 s8, 0x8014978C s8 venue, 0x8012E6F8 u32 slot list,
 * 0x80152028 list head (node: +0 -> {+0 next, +4 car node}), 0x80152698 u32
 * [k] slots 0..3, 0x8014A108 s16 players, 0x8014A110 s32 game mode,
 * 0x8014A118 + 0x4C p player records (+4 edge word: A/B 3, START 4; +0xC
 * repeat word: up 0x400, down 0x800, left 0x1000, right 0x2000, 0x80 held;
 * +0x42 u8 colour; +0x48 profile), 0x80157244 s8 link flag, 0x80151AD0 s16,
 * 0x80150B70 + 0x98 p view records, 0x8017A4E4 text table, 0x80153E88 + 8 p
 * (+1 car, +2..+4 colour, +6 0xA0), 0x801164BE s16, 0x8012E67C s8 [p] team,
 * 0x80138664 s8 [team] team colour, 0x80110E78 / 0x8011103C / 0x80111080 /
 * 0x8011119C / 0x80111230 / 0x8011128C / 0x8011157C / 0x801115C0 / 0x80111604
 * / 0x80111648 / 0x8011168C: 13-byte option tables (row 0 = defaults by car,
 * row 1 + p = player p, by car), 0x801112DC / 0x801113E0 f32 tables (defaults
 * [car], player p at + 0x34 + 52 p + 4 car), 0x80111611 / 0x80111655 /
 * 0x80111699 colour bytes [13 p + car], 0x8015269C / 0x801526A0 / 0x801526A4
 * the three list cursors of row kinds 16..18.
 *
 * fe10-mutate targets: car ; funcs: leave,confirmed_box,mode2_boxes,opt_plain,opt_check,opt_float,player_input,fe_car_screen */
#include "runtime/pp_rt.h"

#define CI(addr, sig, lbl, n, ...) pp_call_i(addr, sig, lbl, n, ##__VA_ARGS__)
#define CV(addr, sig, lbl, n, ...) pp_call_v(addr, sig, lbl, n, ##__VA_ARGS__)
#define A pp_ai

#define NPL     0x8014A108u
#define MODE    0x8014A110u
#define REC(p)  (0x8014A118u + 0x4Cu * (u32)(p))
#define CONF(p) (0x803BA028u + (u32)(p))
#define CAR(p)  (0x803B9FD0u + (u32)(p))
#define ROW(p)  (0x803B28B8u + 4u * (u32)(p))
#define CNT(p)  (0x803BA050u + 4u * (u32)(p))
#define TOP(p)  (0x803BA038u + 4u * (u32)(p))
#define SUM()   ((s32)CI(0x800B3F50u, "", "text_line_height", 0))
#define TEXTW(a) CI(0x800B3FA4u, "ii", "text_width", 2, A(a), A(0xFFFFFFFFu))

/* 0x8039D05C (leave the car select) */
static void leave(void) { CV(0x8039D05Cu, "", "fe_car_leave", 0); }

/* a confirmed player's box (0x803A2204): the view position of the vector
 * 0x803B3030 (0x800A6244 into sp + 0xDC), the width: the text 0x803B857C when
 * every other player is confirmed, else the wider of 0x8017A4E4->+0x25C and
 * (one player waiting) his profile name / (more) 0x8017A4E4->+0x7C; the box
 * 0x800B39BC around it; then 0x8039D6A4 (fp = player). */
static void confirmed_box(u32 fp, s32 p)
{
    pp_st_u32(fp + 0xD0, pp_ld_u32(0x803B3030u));
    pp_st_u32(fp + 0xD4, pp_ld_u32(0x803B3034u));
    pp_st_u32(fp + 0xD8, pp_ld_u32(0x803B3038u));
    CI(0x800B42F0u, "i", "font_size_set", 1, A(pp_ld_s16(0x80151AD0u) == 1 ? 0xD : 0xC));
    CV(0x800A6244u, "iiiii", "title_pos_calc", 5, A((u32)p), A(fp + 0xD0), A(0x80150B70u + 0x98u * (u32)p), A(0), A(fp + 0xDC));
    s32 s4 = pp_ld_s16(fp + 0xDC);
    s32 h = SUM();
    s32 s2 = (s16)(pp_ld_s16(fp + 0xDE) - h);
    s32 waiting = 0, npl = pp_ld_s16(NPL);
    for (s32 q = 0; q < npl; q++) {
        if (q == p || pp_ld_s8(CONF(q)) != 0) continue;
        pp_st_u32(fp + 0xEC, (u32)q);
        waiting++;
    }
    s32 s0, s3;
    if (waiting == 0) {
        s2 = (s16)(s2 + SUM());
        s3 = (s16)SUM();
        s0 = (s16)TEXTW(0x803B857Cu);
    } else {
        s0 = (s16)TEXTW(pp_ld_u32(pp_ld_u32(0x8017A4E4u) + 0x25C));
        s3 = (s16)(SUM() << 1);
        if (waiting == 1) {
            u32 rec = REC(pp_ld_u32(fp + 0xEC));
            if (!(TEXTW(pp_ld_u32(pp_ld_u32(rec + 0x48)) + 0x14) < (u32)s0))
                s0 = (s16)TEXTW(pp_ld_u32(pp_ld_u32(rec + 0x48)) + 0x14);
        } else {
            if (!(TEXTW(pp_ld_u32(pp_ld_u32(0x8017A4E4u) + 0x7C)) < (u32)s0))
                s0 = (s16)TEXTW(pp_ld_u32(pp_ld_u32(0x8017A4E4u) + 0x7C));
        }
    }
    s2 = (s16)(s2 - SUM() / 2);
    CV(0x800B39BCu, "iiiii", "ui_box_move", 5, A(pp_ld_u32(0x803B9FC0u + 4u * (u32)p)),
       A((u32)(s4 - s0 / 2 - 4)), A((u32)(s2 - 4)), A((u32)(s4 + s0 / 2 + 4)), A((u32)(s2 + s3 + 4)));
    pp_st_u16(fp + 0x104, (u16)p);
    CV(0x8039D6A4u, "i", "fe_car_rows_update", 1, A((u32)(s32)(s8)p));
}

/* mode 2: the extra boxes k = 1 .. 0x803BA00C (handle 0x803B9FC0[k] != 0) at
 * the view position of (x, -z / 2, y) 0x803B0358..; width: slot k empty ->
 * 0x8017A4E4->+0x384 (+0x380 when 0x803AF980 != 0), else the wider of its car
 * name (+0xA) and 0x803B8590 / 0x803B85A0. */
static void mode2_boxes(u32 fp)
{
    s32 n = pp_ld_s8(0x803BA00Cu) + 1;
    for (s32 k = 1; k < n; k++) {
        u32 hb = 0x803B9FC0u + 4u * (u32)k;
        if (pp_ld_u32(hb) == 0) continue;
        f32 z = -pp_ld_f32(0x803B035Cu) * 0.5f;
        pp_st_f32(fp + 0xBC, z);
        pp_st_f32(fp + 0xB8, pp_ld_f32(0x803B0358u));
        pp_st_f32(fp + 0xC0, pp_ld_f32(0x803B0360u));
        CV(0x800A6244u, "iiiii", "title_pos_calc", 5, A((u32)k), A(fp + 0xB8), A(0x80150B70u + 0x98u * (u32)k), A(0), A(fp + 0xB4));
        s32 s5 = pp_ld_s16(fp + 0xB4), s2 = pp_ld_s16(fp + 0xB6);
        CI(0x800B42F0u, "i", "font_size_set", 1, A(0xC));
        u32 v1 = pp_ld_u32(0x80152698u + 4u * (u32)k);
        s32 s0, s1;
        if (v1 == 0) {
            if (pp_ld_u32(0x803AF980u) == 0) s0 = (s16)TEXTW(pp_ld_u32(pp_ld_u32(0x8017A4E4u) + 0x384));
            else s0 = (s16)TEXTW(pp_ld_u32(pp_ld_u32(0x8017A4E4u) + 0x380));
            s1 = (s16)SUM();
        } else {
            s0 = (s16)TEXTW(pp_ld_u32(v1) + 0xA);
            if (!(TEXTW(0x803B8590u) < (u32)s0)) s0 = (s16)TEXTW(0x803B85A0u);
            s1 = (s16)(SUM() << 1);
        }
        s2 = (s16)(s2 - SUM() / 2);
        CV(0x800B39BCu, "iiiii", "ui_box_move", 5, A(pp_ld_u32(hb)),
           A((u32)(s5 - s0 / 2 - 4)), A((u32)(s2 - 4)), A((u32)(s5 + s0 / 2 + 4)), A((u32)(s2 + s1 + 4)));
        n = pp_ld_s8(0x803BA00Cu) + 1;
    }
}

/* an option byte of player p (table base, row 1 + p, column = his car) stepped
 * by d, wrapping below 0 to lo_v and at >= lim to 0 (d = 0: the default, row
 * 0), then 0x800C7578 (profile, car, id, value) */
static void opt_plain(u32 base, s32 p, s32 d, s32 lo_v, s32 lim, u32 id)
{
    s32 car = pp_ld_s8(CAR(p));
    u32 b = base + 13u * (u32)p + (u32)car + 0xD;
    s32 v;
    if (d) {
        pp_st_u8(b, (u8)(pp_ld_s8(b) + d));
        v = pp_ld_s8(b);
        if (v < 0) { pp_st_u8(b, (u8)lo_v); v = pp_ld_s8(b); }
        else if (v >= lim) { pp_st_u8(b, 0); v = pp_ld_s8(b); }
    } else {
        pp_st_u8(b, pp_ld_u8(base + (u32)car));
        v = pp_ld_s8(b);
    }
    CV(0x800C7578u, "iiii", "profile_car_part_set", 4, A(pp_ld_u32(REC(p) + 0x48)), A((u32)car & 0xFF), A(id), A((u32)v));
}

/* as opt_plain, the step repeated until the check chk (player, value) accepts */
static void opt_check(u32 base, s32 p, s32 d, s32 lo_v, s32 lim, u32 chk, const char *lbl, u32 id)
{
    u32 b;
    s32 car;
    if (d) {
        do {
            b = base + 13u * (u32)p + (u32)(s32)pp_ld_s8(CAR(p)) + 0xD;
            pp_st_u8(b, (u8)(pp_ld_s8(b) + d));
            s32 v = pp_ld_s8(b);
            if (v < 0) pp_st_u8(b, (u8)lo_v);
            else if (v >= lim) pp_st_u8(b, 0);
        } while (CI(chk, "ii", lbl, 2, A((u32)p), A((u32)(s32)pp_ld_s8(b))) == 0);
        car = pp_ld_s8(CAR(p));
        b = base + 13u * (u32)p + (u32)car + 0xD;
    } else {
        car = pp_ld_s8(CAR(p));
        b = base + 13u * (u32)p + (u32)car + 0xD;
        pp_st_u8(b, pp_ld_u8(base + (u32)car));
    }
    CV(0x800C7578u, "iiii", "profile_car_part_set", 4, A(pp_ld_u32(REC(p) + 0x48)), A((u32)car & 0xFF), A(id), A((u32)(s32)pp_ld_s8(b)));
}

/* an f32 option (table base: defaults [car], player p at + 0x34 + 52 p + 4 car)
 * stepped by d x step, wrapping below lo to 1.5 and above hi (kind 13: the f32
 * 0x803B9794, kind 14: the immediate 1.5) to 0.75 (d = 0:
 * the default); 0x800C7578 (profile, car, id, (s8)(v x 100 - 75)) */
static void opt_float(u32 base, s32 p, s32 d, f32 step, f32 lo, f32 hi, u32 id)
{
    s32 car = pp_ld_s8(CAR(p));
    u32 v0 = base + 52u * (u32)p + 4u * (u32)car + 0x34;
    f32 f0;
    if (d) {
        f32 dd = (f32)d * step;
        pp_st_f32(v0, pp_ld_f32(v0) + dd);
        f0 = pp_ld_f32(v0);
        if (f0 < lo) { pp_st_f32(v0, 1.5f); f0 = pp_ld_f32(v0); }
        else if (hi < f0) { pp_st_f32(v0, 0.75f); f0 = pp_ld_f32(v0); }
    } else {
        pp_st_f32(v0, pp_ld_f32(base + 4u * (u32)car));
        f0 = pp_ld_f32(v0);
    }
    f32 t = f0 * 100.0f - 75.0f;
    CV(0x800C7578u, "iiii", "profile_car_part_set", 4, A(pp_ld_u32(REC(p) + 0x48)), A((u32)car & 0xFF), A(id), A((u32)(s32)(s8)pp_f2i_s32(t)));
}

/* a player still choosing (0x803A24B4): his box, A / B confirms (0x800B5FC4,
 * 0x803BA028[p] = 1, the race-entry record 0x80153E88 + 8 p: +6 0xA0, +1 car,
 * +2..+4 the colour: team colour in battle (mode 6, 0x801164BE == 0), else
 * the car's colour bytes; frame counter 0x803BA030 = 0); up / down (sound 0x28
 * / 0x27) move the cursor row wrapping over the row count; left / right
 * (d = -1 / +1; 0x80 alone: d = 0) step the row's option by its kind (jump
 * table 0x803B9740) unless the input is not armed (sound 0x2A); then the
 * visible window, the car shown (0x800CCA04 (profile, car) when it changed),
 * the mode-2 boxes, 0x8039D6A4 and 0x8039D300 (p). */
static void player_input(u32 fp, s32 p)
{
    u32 rec = REC(p);
    CV(0x800B39BCu, "iiiii", "ui_box_move", 5, A(pp_ld_u32(0x803B9FC0u + 4u * (u32)p)), A(0xFFFFFFECu), A(0), A(0xFFFFFFF6u), A(0xA));
    u32 e = pp_ld_u32(rec + 4);
    if (e & 3) {
        CV(0x800B5FC4u, "i", "resource_type_select", 1, A(e));
        u32 v0 = 0x80153E88u + 8u * (u32)p;
        pp_st_u8(CONF(p), 1);
        pp_st_u8(v0 + 6, 0xA0);
        s32 car = pp_ld_s8(CAR(p));
        pp_st_u8(v0 + 1, (u8)car);
        if (pp_ld_s32(MODE) == 6 && pp_ld_s16(0x801164BEu) == 0) {
            u8 c = pp_ld_u8(0x80138664u + (u32)(s32)pp_ld_s8(0x8012E67Cu + (u32)p));
            pp_st_u8(v0 + 2, c);
            pp_st_u8(v0 + 3, c);
            pp_st_u8(v0 + 4, c);
        } else {
            u32 o = 13u * (u32)p + (u32)car;
            pp_st_u8(v0 + 2, pp_ld_u8(0x80111611u + o));
            pp_st_u8(v0 + 3, pp_ld_u8(0x80111655u + o));
            pp_st_u8(v0 + 4, pp_ld_u8(0x80111699u + o));
        }
        pp_st_u32(0x803BA030u, 0);
    }
    u32 v = pp_ld_u32(rec + 0xC);
    s32 s0;
    if (v & 0x400) {
        CI(0x80092360u, "iiii", "snd_play", 4, A(0x28), A(0), A(1), A(0));
        s32 r = pp_ld_s32(ROW(p)) - 1;
        pp_st_u32(ROW(p), (u32)r);
        if (r < 0) pp_st_u32(ROW(p), pp_ld_u32(CNT(p)) - 1);
        goto window;
    }
    if (v & 0x800) {
        CI(0x80092360u, "iiii", "snd_play", 4, A(0x27), A(0), A(1), A(0));
        s32 r = pp_ld_s32(ROW(p)) + 1;
        pp_st_u32(ROW(p), (u32)r);
        if (!(r < pp_ld_s32(CNT(p)))) pp_st_u32(ROW(p), 0);
        goto window;
    }
    if (!(v & 0x3080)) goto window;
    {
        s32 d = (v & 0x1000) ? -1 : (v & 0x2000) ? 1 : 0;
        if (pp_ld_s8(0x803BA048u + (u32)p) == 0 || (d == 0 && pp_ld_s8(0x803BA04Cu + (u32)p) == 0)) {
            CI(0x80092360u, "iiii", "snd_play", 4, A(0x2A), A(0), A(1), A(0));
            s0 = pp_ld_s8(CAR(p));
            goto shown;
        }
        u32 kind = pp_ld_u32(0x803BA060u + 0x4Cu * (u32)p + 4u * pp_ld_u32(ROW(p)));
        switch (kind < 19 ? kind : 19) {   /* jump table 0x803B9740 */
        case 0: {   /* the car: the list index wraps over the list length until 0x800F7620 accepts */
            if (d) {
                u32 s1 = 0x803B9FD4u + (u32)p, s2 = 0x803BA020u + 2u * (u32)p, s4 = 0x803B9FD8u + 13u * (u32)p;
                s32 i;
                do {
                    pp_st_u8(s1, (u8)(pp_ld_s8(s1) + d));
                    i = pp_ld_s8(s1);
                    if (i < 0) { pp_st_u8(s1, (u8)(pp_ld_s16(s2) - 1)); i = pp_ld_s8(s1); }
                    else if (!(i < pp_ld_s16(s2))) { pp_st_u8(s1, 0); i = pp_ld_s8(s1); }
                } while (CI(0x800F7620u, "ii", "unl_car_unlocked", 2, A((u32)p), A((u32)(s32)pp_ld_s8(s4 + (u32)i))) == 0);
            }
            pp_st_u8(CAR(p), pp_ld_u8(0x803B9FD8u + 13u * (u32)p + (u32)(s32)pp_ld_s8(0x803B9FD4u + (u32)p)));
            if (pp_ld_s32(MODE) == 6) pp_st_u8(rec + 0x42, 6);
            else pp_st_u8(rec + 0x42, (u8)CI(0x800CDDE8u, "i", "profile_colour_get", 1, A(pp_ld_u32(rec + 0x48))));
            {
                u32 s1 = 0x80110E78u + 13u * (u32)p;
                u8 c = pp_ld_u8(rec + 0x42);
                for (s32 k = 0; k < 13; k++) pp_st_u8(s1 + (u32)k + 0xD, c);
            }
            /* 0x8039E3BC takes the player in t4 (IPA map 8039E3BC=t4) */
            CV(0x8039E3BCu, "i", "fe_car_rows_build", 1, A((u32)p));
            pp_st_u32(0x803B9BA0u + 4u * (u32)p, 1);
            break;
        }
        case 1: {   /* colour 0..7 until 0x800F75EC accepts (battle: odd colours skipped) */
            if (pp_ld_s32(MODE) == 6) { pp_st_u32(fp + 0x100, 0); break; }
            u32 s1 = 0x80110E78u + 13u * (u32)p;
            s32 a2;
            if (d) {
                for (;;) {
                    u32 b;
                    do {
                        b = s1 + (u32)(s32)pp_ld_s8(CAR(p)) + 0xD;
                        pp_st_u8(b, (u8)(pp_ld_s8(b) + d));
                        a2 = pp_ld_s8(b);
                        if (a2 < 0) { pp_st_u8(b, 7); a2 = pp_ld_s8(b); }
                        else if (a2 >= 8) { pp_st_u8(b, 0); a2 = pp_ld_s8(b); }
                    } while (CI(0x800F75ECu, "ii", "unl_trans_unlocked", 2, A((u32)p), A((u32)a2)) == 0);
                    if (pp_ld_s32(MODE) != 6) break;
                    if (!(pp_ld_s8(s1 + (u32)(s32)pp_ld_s8(CAR(p)) + 0xD) & 1)) break;
                }
                a2 = pp_ld_s8(s1 + (u32)(s32)pp_ld_s8(CAR(p)) + 0xD);
            } else {
                s32 car = pp_ld_s8(CAR(p));
                u32 b = 0x80110E78u + 13u * (u32)p + (u32)car + 0xD;
                pp_st_u8(b, pp_ld_u8(0x80110E78u + (u32)car));
                a2 = pp_ld_s8(b);
            }
            pp_st_u8(rec + 0x42, (u8)a2);
            CV(0x800CDCACu, "ii", "profile_colour_set", 2, A(pp_ld_u32(rec + 0x48)), A((u32)a2 & 0xFF));
            break;
        }
        case 2:  opt_plain(0x8011103Cu, p, d, 2, 3, 0); break;
        case 3:  opt_check(0x80111080u, p, d, 8, 9, 0x800F7604u, "unl_engine_unlocked", 1); break;
        case 4:  opt_check(0x8011119Cu, p, d, 4, 5, 0x800F75D0u, "unl_tire_unlocked", 2); break;
        case 5:  opt_check(0x80111230u, p, d, 5, 6, 0x800F75B0u, "unl_frame_unlocked", 3); break;
        case 6: {   /* 0..1 (0..2 in mode 4) */
            s32 car = pp_ld_s8(CAR(p));
            u32 b = 0x8011128Cu + 13u * (u32)p + (u32)car + 0xD;
            s32 a3;
            if (d) {
                pp_st_u8(b, (u8)(pp_ld_s8(b) + d));
                a3 = pp_ld_s8(b);
                s32 mode = pp_ld_s32(MODE);
                if (a3 < 0) { pp_st_u8(b, mode == 4 ? 2 : 1); a3 = pp_ld_s8(b); }
                else if ((mode == 4 ? 2 : 1) < a3) { pp_st_u8(b, 0); a3 = pp_ld_s8(b); }
            } else {
                pp_st_u8(b, pp_ld_u8(0x8011128Cu + (u32)car));
                a3 = pp_ld_s8(b);
            }
            CV(0x800C7578u, "iiii", "profile_car_part_set", 4, A(pp_ld_u32(rec + 0x48)), A((u32)car & 0xFF), A(4), A((u32)a3));
            break;
        }
        case 7:  opt_plain(0x80111604u, p, d, 0x1F, 0x20, 5); break;
        case 8:  opt_plain(0x80111648u, p, d, 0x1F, 0x20, 6); break;
        case 9:  opt_plain(0x8011168Cu, p, d, 0x1F, 0x20, 7); break;
        case 10: {   /* team 0..3, stepped again while every other player has the same team */
            u32 t = 0x8012E67Cu + (u32)p;
            if (!d) { pp_st_u8(t, (u8)p); break; }
            s32 npl = pp_ld_s16(NPL), same = 1;
            do {
                pp_st_u8(t, (u8)(pp_ld_s8(t) + d));
                s32 a0 = pp_ld_s8(t);
                if (a0 < 0) pp_st_u8(t, 3);
                else if (!(a0 < 4)) pp_st_u8(t, 0);
                for (s32 q = 0; q < npl; q++)
                    if (q != p && pp_ld_s8(0x8012E67Cu + (u32)q) != pp_ld_s8(t)) same = 0;
            } while (same == 1);
            break;
        }
        case 11: opt_plain(0x8011157Cu, p, d, 0x14, 0x15, 8); break;
        case 12: {   /* 0..9: its sound (0x80091C04 the old one, 0x80092360 (0x1A + v) the new) */
            s32 car = pp_ld_s8(CAR(p));
            pp_st_u32(fp + 0x100, 0);
            u32 s1 = 0x801115C0u + 13u * (u32)p;
            if (d) {
                u32 b = s1 + (u32)car + 0xD;
                pp_st_u8(b, (u8)(pp_ld_s8(b) + d));
                s32 w = pp_ld_s8(b);
                if (w < 0) pp_st_u8(b, 9);
                else if (!(w < 10)) pp_st_u8(b, 0);
            } else pp_st_u8(s1 + (u32)car + 0xD, pp_ld_u8(0x801115C0u + (u32)car));
            u32 s2 = 0x803BA1D0u + 4u * (u32)p;
            CV(0x80091C04u, "i", "snd_free", 1, A(pp_ld_u32(s2)));
            u32 h = CI(0x80092360u, "iiii", "snd_play", 4,
                       A((u32)(pp_ld_s8(s1 + (u32)(s32)pp_ld_s8(CAR(p)) + 0xD) + 0x1A)), A(0), A(1), A(0));
            car = pp_ld_s8(CAR(p));
            pp_st_u32(s2, h);
            CV(0x800C7578u, "iiii", "profile_car_part_set", 4, A(pp_ld_u32(rec + 0x48)), A((u32)car & 0xFF), A(9),
               A((u32)(s32)pp_ld_s8(s1 + (u32)car + 0xD)));
            break;
        }
        case 13: opt_float(0x801112DCu, p, d, pp_ld_f32(0x803B978Cu), pp_ld_f32(0x803B9790u), pp_ld_f32(0x803B9794u), 0xA); break;
        case 14: opt_float(0x801113E0u, p, d, pp_ld_f32(0x803B9798u), pp_ld_f32(0x803B979Cu), 1.5f, 0xB); break;
        case 15: {   /* 0..10 -> 0x800B2658 (car, player, v) */
            s32 car = pp_ld_s8(CAR(p));
            u32 b = 0x803B28B0u + 2u * (u32)p;
            s32 a2;
            if (d) {
                pp_st_s16(b, (s16)(pp_ld_s16(b) + d));
                a2 = pp_ld_s16(b);
                if (a2 < 0) { pp_st_s16(b, 10); a2 = pp_ld_s16(b); }
                else if (a2 >= 11) { pp_st_s16(b, 0); a2 = pp_ld_s16(b); }
            } else {
                pp_st_s16(b, 0);
                a2 = pp_ld_s16(b);
            }
            CV(0x800B2658u, "iii", "sfx_stop", 3, A((u32)car), A((u32)p), A((u32)a2));
            break;
        }
        case 16: case 17: case 18: {   /* the list cursors 0x8015269C + 4 (kind - 16): 0x8039E200 (s1 cursor, s2 d) */
            u32 c = 0x8015269Cu + 4u * (kind - 16);
            u32 r = CI(0x8039E200u, "ii", "fe_car_ghost_next", 2, A(pp_ld_u32(c)), A((u32)(s32)(s8)d));
            pp_st_u32(c, r);
            break;
        }
        default: break;
        }
        if (pp_ld_u32(fp + 0x100) != 0) CV(0x800B5F88u, "i", "audio_doppler", 1, A(pp_ld_u32(rec + 0xC)));
    }
window:
    {
        s32 r1 = pp_ld_s32(ROW(p)) - 1, top = pp_ld_s32(TOP(p)), cnt = pp_ld_s32(CNT(p));
        s0 = pp_ld_s8(CAR(p));
        if (r1 < top) { pp_st_u32(TOP(p), (u32)r1); top = r1; }
        if (top < r1) { pp_st_u32(TOP(p), (u32)r1); top = r1; }
        if (cnt - 3 < top) { pp_st_u32(TOP(p), (u32)(cnt - 3)); top = cnt - 3; }
        if (!(top > 0)) pp_st_u32(TOP(p), 1);
        pp_st_u8(0x803BA048u + (u32)p, 1);
    }
shown:
    {
        u32 s1 = 0x803BA018u + 2u * (u32)p;
        s32 v0 = pp_ld_s16(s1);
        if (v0 != s0) {
            if (v0 >= 0) {
                CV(0x800CCA04u, "ii", "profile_car_set", 2, A(pp_ld_u32(rec + 0x48)), A((u32)s0 & 0xFF));
                s0 = pp_ld_s8(CAR(p));
            }
            pp_st_s16(s1, (s16)s0);
        }
    }
    if (pp_ld_s32(MODE) == 2) mode2_boxes(fp);
    pp_st_u16(fp + 0x104, (u16)p);
    CV(0x8039D6A4u, "i", "fe_car_rows_update", 1, A((u32)(s32)(s8)p));
    CV(0x8039D300u, "i", "fe_car_stat_factors", 1, A((u32)p));
}

/* 0x803A1EAC (car select, state 0x100).
 * Slot table base 0x803BA010 = 0x8012E6F8 (+ 12 x (venue + 6 if 0x80152570)
 * in attract). Entry: a state change while the screen runs (0x801174BC != 1
 * and != the current state): 0x803A0498, request 0x40000, return; else
 * 0x801174BC = 1. Slots 1..3 (0x80152698[k]) keep their node only while it is
 * still in the list 0x80152028 (with a car node 0x800A1A3C accepts) or is one
 * of the three base entries 0x803BA010 + 0/4/8; else 0. Set-up 0x803A0FD8
 * while 0x803B28A8 == 0; per-frame 0x8039EF08. A player whose car record is
 * gone (0x800A361C) -> leave 0x8039D05C, state 0x20; link flag 0x80157244 ->
 * leave, state 4 (both clear the frame counter 0x803BA030). Frame counter + 1.
 * Per player (not every one confirmed yet): START un-confirms a confirmed
 * player, else sound 0x26, leave, back to SELECT TRACK (0x80). A confirmed
 * player gets his box (confirmed_box), the others player_input(). Then
 * 0x803BA02C = every player confirmed; when it is and the counter reached 10:
 * 0x800C92DC (0.0, 3.0), request 0x40000 (the race), leave, mode 3:
 * 0x800F34D8; mode 2: 0x800CBE8C on every list node, the slots 1..
 * 0x803BA00C compacted twice (an empty slot takes the next one's node);
 * 0x800D7E88 (0). */
void fe_car_screen(void)
{
    PP_FRAME_ROM(fp, 0x108);
    pp_st_u32(fp + 0x100, 1);
    if (pp_ld_s8(0x80156994u) == 0) pp_st_u32(0x803BA010u, pp_ld_u32(0x8012E6F8u));
    else {
        s32 v1 = pp_ld_s8(0x80152570u) != 0 ? 6 : 0;
        pp_st_u32(0x803BA010u, (u32)((v1 + pp_ld_s8(0x8014978Cu)) * 12) + pp_ld_u32(0x8012E6F8u));
    }
    u32 st0 = pp_ld_u32(0x801174BCu);
    if (st0 != 1) {
        if (pp_ld_u32(0x801174B4u) != st0) {
            CV(0x803A0498u, "", "fe_car_ghosts", 0);
            CV(0x800B5570u, "i", "set_next_game_state", 1, A(0x40000));
            return;
        }
        pp_st_u32(0x801174BCu, 1);
    }
    for (s32 k = 1; k < 4; k++) {
        u32 slot = 0x80152698u + 4u * (u32)k;
        u32 s1 = pp_ld_u32(0x80152028u);
        while (s1 != 0) {
            u32 n = pp_ld_u32(s1);
            u32 v1 = pp_ld_u32(n + 4), s2 = pp_ld_u32(n);
            if ((v1 == 0 || CI(0x800A1A3Cu, "i", "pak_enabled_get", 1, A(pp_ld_u8(pp_ld_u32(v1) + 0x10))) != 0)
                && s1 == pp_ld_u32(slot)) break;
            s1 = s2;
        }
        if (s1 == 0) {
            u32 base = pp_ld_u32(0x803BA010u), cur = pp_ld_u32(slot);
            for (s32 j = 0; j < 3; j++)
                if (base + 4u * (u32)j == cur) { s1 = cur; break; }
        }
        pp_st_u32(slot, s1);
    }
    if (pp_ld_s8(0x803B28A8u) == 0) CV(0x803A0FD8u, "", "fe_car_setup", 0);
    CV(0x8039EF08u, "", "fe_car_frame", 0);
    for (s32 p = 0; p < pp_ld_s16(NPL); p++) {
        u32 v = pp_ld_u32(pp_ld_u32(pp_ld_u32(REC(p) + 0x48)) + 8);
        if (v == 0) continue;
        if (CI(0x800A361Cu, "i", "pak_present_get", 1, A(pp_ld_u8(pp_ld_u32(v) + 0x10))) != 0) {
            leave();
            CV(0x800B5570u, "i", "set_next_game_state", 1, A(0x20));
            pp_st_u32(0x803BA030u, 0);
            return;
        }
    }
    if (pp_ld_s8(0x80157244u) != 0) {
        leave();
        CV(0x800B5570u, "i", "set_next_game_state", 1, A(4));
        pp_st_u32(0x803BA030u, 0);
        return;
    }
    pp_st_u32(0x803BA030u, pp_ld_u32(0x803BA030u) + 1);
    s32 npl = pp_ld_s16(NPL);
    for (s32 p = 0; p < npl; p = (s16)(p + 1)) {
        if (pp_ld_s8(0x803BA02Cu) == 0 && (pp_ld_u32(REC(p) + 4) & 4)) {
            if (pp_ld_s8(CONF(p)) == 1) pp_st_u8(CONF(p), 0);
            else {
                CI(0x80092360u, "iiii", "snd_play", 4, A(0x26), A(0), A(1), A(0));
                leave();
                CV(0x800B5570u, "i", "set_next_game_state", 1, A(0x80));
                pp_st_u32(0x803BA030u, 0);
                return;
            }
        }
        if (pp_ld_s8(CONF(p)) != 0) confirmed_box(fp, p);
        else player_input(fp, p);
        npl = pp_ld_s16(NPL);
    }
    pp_st_u8(0x803BA02Cu, 1);
    for (s32 q = 0; q < npl; q++)
        if (pp_ld_s8(CONF(q)) == 0) pp_st_u8(0x803BA02Cu, 0);
    if (pp_ld_s8(0x803BA02Cu) == 0) return;
    if (pp_ld_s32(0x803BA030u) < 10) return;
    CV(0x800C92DCu, "ff", "speed_mode0_wrapper", 2, pp_af(0.0f), pp_af(3.0f));
    CV(0x800B5570u, "i", "set_next_game_state", 1, A(0x40000));
    leave();
    if (pp_ld_s32(MODE) == 3) CV(0x800F34D8u, "", "net_session_update", 0);
    if (pp_ld_s32(MODE) == 2) {
        for (u32 s0 = pp_ld_u32(0x80152028u); s0 != 0; s0 = pp_ld_u32(pp_ld_u32(s0)))
            CV(0x800CBE8Cu, "i", "menu_transition", 1, A(s0));
        s32 n = pp_ld_s8(0x803BA00Cu);
        for (int pass = 0; pass < 2; pass++)
            for (s32 k = 1; k < n; k++) {
                u32 a = 0x80152698u + 4u * (u32)k;
                if (pp_ld_u32(a) != 0) continue;
                u32 nx = pp_ld_u32(a + 4);
                pp_st_u32(a + 4, 0);
                pp_st_u32(a, nx);
            }
    }
    CV(0x800D7E88u, "i", "controls_map_apply", 1, A(0));
}

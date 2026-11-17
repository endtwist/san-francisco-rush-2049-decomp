/* game/frontend/fe10_carfns1.c — front-end overlay (image A) statics of the
 * car-select screen (front-end state 0x100), hand-ported 1:1 from the ROM
 * disassembly (tools/playable/mdis.py ADDR fn --dump
 * game/frontend/fixtures/car.bin.gz), lane fe10 (docs/076). Every ROM
 * store and call is kept, in ROM order; every value is read from the mirror
 * (no ROM data compiled in). Callers: the car-select handler 0x803A1EAC
 * (fe10_car.c) and its set-up 0x803A0FD8 (fe10_carsetup.c); callees that are
 * separate ROM functions (overlay statics included) are called through
 * pp_call. Registered for image A (origin 'A') by
 * game/frontend/fe10_adapters.c (fe10_carfns1_entries[]).
 *
 * 0x8039D05C fe_car_leave() (frame 0x18; clobbers s0..s7 / fp unsaved):
 *   resource releases 0x800A4AC4 (0x3E; attract: 0x50, 0x3D; else venue s8
 *   0x8014978C >= 6 ? 0x50 : 0x51); the four boxes 0x803B9FC0.. (!= 0:
 *   0x800DC720, = 0); per player p: the 44 0x40-byte object records
 *   0x803AF9A8 + 0xB00 p (+4 sound handle != -1: 0x80090254 ((s16)h), = -1),
 *   0x803B9B90[p] = 0, the two handles 0x803B25CC + 8 p (same); player 0
 *   only: the 11 0x34-byte records 0x803B2618 (s16 +0 != -1: 0x80090254,
 *   +0 / +2 = -1) and the handle 0x803B25C8. 0x803B28AC (!= 0: 0x800B358C,
 *   = 0); 0x800B557C; f32 0x80154188 = 90.0, s16 0x80151AD0 = 1;
 *   0x800A5A40, 0x800A5B3C; per player 0x80091C04 (0x803BA1D0[p]); s8
 *   0x803B28A8 = 0 (screen not set up).
 * 0x803A0498 fe_car_ghosts() (frame 0x68; the ghost slots): slots
 *   0x80152698[0..3] = 0, frame words sp+0x54..0x64 = 0, s16 0x803BA01A..1E
 *   = -1 (players 1..3's car shown; not player 0's). Game mode (s32
 *   0x8014A110) 2 only. A node n (list 0x80152028: n +0 -> data, data +0 ->
 *   next; or one of the three slot-table entries 0x803BA010 + 0/4/8, those
 *   with data +0x28 != 0) counts when data +8 (s8) = venue and data +9 (u8) =
 *   s8 0x80152570; f32 data +0x20 is its time; 0x800CC804 (n) must accept it.
 *   s8 0x801426EC != 0: every such node inserted into slots 1..3 by time,
 *   fastest first (the slots behind move up). Else: the best own node (also
 *   0x8008AD04 (data + 0xA, profile + 0x14) == 0 and data +0x18 / +0x1C =
 *   profile +0xC / +0x10; profile = *(0x8014A118 + 0x48)); none: every node
 *   inserted by time slowest-first from slot 3 down, then empty slots 1..2
 *   compacted; found: its two faster (sp+0x54 / +0x58) and two slower (+0x60
 *   / +0x64) neighbours, slots 1.. = +0x54, +0x58, best, +0x60, +0x64 (non-0,
 *   at most 3). Not attract: slots 2 / 3 (!= 0) -> 0x800CBE8C, = 0.
 * 0x8039D300 fe_car_stat_factors(p) (leaf): the four f32 products 0x803BA190 +
 *   16 p [i] = 0x803B28C8 [c1] x 0x803B2948 [c2] x 0x803B2978 [c3] x
 *   0x803B2A08 [c4] x 0x803B2A58 [c5] (16-byte f32 rows, ck = s8 option byte
 *   of the player's car (0x803B9FD0[p]) in the tables 0x80110E78 /
 *   0x8011103C / 0x80111080 / 0x8011119C / 0x80111230, row 1 + p).
 * 0x8039D494 fe_car_row_ok(k, p) (leaf): 1 when row kind k is offered to
 *   player p: 13 / 14 need s8 0x801407D0; not attract: 11 not at venues
 *   0..5, no 0x11 / 0x12; 0x803AF980 == 0: no 0x10..0x12; 6 not in modes 2 /
 *   6; 7..9 not in mode 6 with s16 0x801164BE == 0; 7 / 8 / 9 need bit 1 / 2
 *   / 4 of s8 0x803B3020[car]; 10 only in mode 6; 0x10..0x12 only in mode 2;
 *   never 12, 15.
 * 0x8039E3BC fe_car_rows_build(p) (player in t4; frame 0x18): the row-kind
 *   list of player p: count 0x803BA050[p] = 0, then each kind 0..18 that
 *   0x8039D494 (k, p) offers appended to 0x803BA060 + 0x4C p.
 * 0x8039FF04 fe_car_rows_setup() (frame 0x50; player = the byte at the
 *   caller's sp + 3; clobbers s0..s7 / fp / f20..f30 unsaved): the word
 *   0x803B305C into sp+0x4C; s16 0x80151AD0 == 1: f32 0x803B3060 = 1.0. Each
 *   of the player's 44 object records 0x803AF9A8 + 0xB00 p without an object
 *   (+4 == -1): +0xC = identity (memcpy 0x8011418C, 0x24), text id
 *   0x803AF984[+0] -> 0x80092E2C (id, 0, language - 1, 1) -> 0x8008E398 (str,
 *   +0xC, -1, kind 0..2 ? 0x42000 : 0) -> +4, 0x8008E06C ((s16)h, sp+0x4C),
 *   0x8008AE8C (h, 1, 15), 0x8008B0D8 (h, 0, 1 << p). Then the record's
 *   texts (0x800B24EC (0x803B8630 / 8640 / 8648 / 864C, sp+0x46, 0, language
 *   - 1, 1) -> 0x8008D870 (s16 +0x986 / +0x9C6 / +0xA06 / +0xA86, v, -1)) and
 *   matrices +0x98C / +0xA0C / +0xA4C / +0xA8C / +0xACC (identity,
 *   0x800B5898 (f32 0x803B96F8, m), positions from 0x803B96FC..0x803B971C,
 *   105 / 115, 100, 200 scaled by 1 / f32 0x803B3060, 0x8008B32C (m, m,
 *   0.5), 0x800B5940 (f32 0x803B9710, m)); mode 2: 0x8008B0D8 (+0x984, 0,
 *   15); 0x803B9B90[p] = 0x803B9BA0[p] = 1; 0x800B82C8.
 * 0x8039E200 fe_car_ghost_next(s1 cursor, s2 d) (frame 0x18; stores the
 *   caller's s2 at its sp+0x1C = the caller's sp + 4; returns the new
 *   cursor): from the cursor (0: d > 0 the list head 0x80152028, else the
 *   third slot-table entry 0x803BA010 + 8) step through the list 0x80152028
 *   then the slot-table entries (d > 0 forward, else backward) to the first
 *   node of this venue / 0x80152570 that is not in slots 1..3 and whose data
 *   (+4 == 0, or 0x800CC804 accepts it) has +0x24 != 0; 0 when none.
 * 0x8039D6A4 fe_car_rows_update(p) (player in fp; frame 0x98; stores the caller's
 *   fp at its sp+0x98 = the caller's sp + 0): the rows of the player's
 *   option list, while 0x803B9B90[p] != 0. Camera: the scroll origin f20 =
 *   f32 0x803B25B8 - cursor x (row pitch 0x803B25B0 x scale 0x803B25AC, or
 *   the window 0x803B25B8 - 0x803B25BC spread over the row count
 *   0x803BA050[p] - 1 when that is smaller); record 0x803AF9A8 + 0xB00 p:
 *   f32 +0x9C8 advances by 0x803B9610 x frame step 0x8002EB94 (wraps at
 *   0x803B9610); +0x9F0..+0x9F8 the camera position from 0x803B25B4 /
 *   0x803B25C0 / 0x803B25C4; unless 0x803B9BA0[p] (snap) the height +0x9F4
 *   eases from its old value at speed 0x803BA200[p] (|d| x 60 x scale / 10
 *   clamped to 180..540 x scale; arrived: 180 x scale); its matrix +0x9CC
 *   (0x8008B32C (identity 0x8011418C, m, scale x 0x803B9614), 0x800B5940
 *   (+0x9C8, m), 0x800B5898 (0x803B9618, m)). Rows k 0..18 (0x40-byte
 *   records): highlight +8 rises (0x803B9620) to 0x803B961C on the cursor's
 *   row kind (0x803BA060 + 0x4C p), else falls (0x803B9624) to 0 (snap: at
 *   once); y +0x34 = the row slot (snap) or eased towards it at speed
 *   0x803BA210[p] (no clamp at arrival); +0x30 / +0x38 x / z; the mirrored
 *   matrix +0x4F0..+0x4F8 / +0x4C8; matrices +0xC / +0x4CC (0x8008B32C,
 *   0x800B5898 (+8 - 0x803B9618)); text 0x803B8650 (highlighted) / 0x803B8660
 *   (0x800B24EC) -> 0x8008D870 (s16 +6 / +0x4C6); alpha +0x3C (0 outside
 *   the window, faded over one row pitch at its edges, 0 when 0x8039D494
 *   (k, p) does not offer the row) -> +0x4FC and the colour word
 *   0x803B3064 -> 0x8008E06C (+6 / +0x4C6, colour); not offered or invisible
 *   or the player confirmed (0x803BA028[p] == 1): 0x8008AE8C (+4 / +0x4C4,
 *   1, 15), else 0x8008B0D8 (.., 0, 1 << p). The models +0xA04 / +0xA44
 *   (confirmed: hidden, +0x9F8 = 2000.0) and +0xA84 / +0xAC4 (every player
 *   confirmed, s8 0x803BA02C == 1: hidden). No row moved: 0x803BA210[p] =
 *   0. 0x803B9BA0[p] = 0.
 * 0x8039156C fe_car_slots_reset() (leaf): u8 0x80153E88 + 8 k + 1 = k (k 0..12);
 *   the 16 12-byte records 0x803BA230..: +0 = -1 (w), +5 = 0xFF, +4 = 0.
 * 0x80391470 fe_car_models_reset() (leaf): the 52 0x18-byte records
 *   0x803BA2F0..: +0 0, +1 1, +2 0, +4 -1 (w), +3 0, +8..+A 0xFF, +0xC -1
 *   (w), +0x10 / +0x14 f32 -1.0; bytes 0x8013FE90..0x8013FEC3 = 0.
 * Globals: 0x8014A108 s16 players, 0x8014A110 s32 game mode, 0x80156994 s8
 * attract, 0x8014978C s8 venue, 0x80140BDC u8 language.
 *
 * fe10-mutate targets: car_leave,car_ghosts,car_d300,car_d494,car_e3bc,car_ff04,car_e200,car_156c,car_1470,car_d6a4 ; funcs: fe_car_leave,tm,here,mine,ins_down,ins_up,neighbour,fe_car_ghosts,fe_car_stat_factors,fe_car_row_ok,fe_car_rows_build,ident,lang1,text,scale,fe_car_rows_setup,fe_car_ghost_next,fe_car_slots_reset,rec18,fe_car_models_reset,fabs32,fade,fe_car_rows_update */
#include "runtime/pp_rt.h"
#include <string.h>

#define CI(addr, sig, lbl, n, ...) pp_call_i(addr, sig, lbl, n, ##__VA_ARGS__)
#define CV(addr, sig, lbl, n, ...) pp_call_v(addr, sig, lbl, n, ##__VA_ARGS__)
#define A pp_ai

#define NPL    0x8014A108u
#define MODE   0x8014A110u
#define ATTR   0x80156994u
#define VENUE  0x8014978Cu
#define F2570  0x80152570u
#define LANG   0x80140BDCu
#define HEAD   0x80152028u
#define SLOTS  0x80152698u
#define SBASE  0x803BA010u
#define SND(h) CV(0x80090254u, "i", "scene_node_release_one", 1, A((u32)(s32)(s16)(h)))
#define MIVG(n) CI(0x800CC804u, "i", "menu_item_value_get", 1, A(n))

/* ---- 0x8039D05C ---------------------------------------------------------- */
void fe_car_leave(void)
{
    PP_FRAME_ROM(fp, 0x18); (void)fp;
    CV(0x800A4AC4u, "i", "res_release_by_owner", 1, A(0x3E));
    if (pp_ld_s8(ATTR) != 0) {
        CV(0x800A4AC4u, "i", "res_release_by_owner", 1, A(0x50));
        CV(0x800A4AC4u, "i", "res_release_by_owner", 1, A(0x3D));
    } else if (pp_ld_s8(VENUE) >= 6) CV(0x800A4AC4u, "i", "res_release_by_owner", 1, A(0x50));
    else CV(0x800A4AC4u, "i", "res_release_by_owner", 1, A(0x51));
    for (u32 a = 0x803B9FC0u; a < 0x803B9FD0u; a += 4) {
        u32 h = pp_ld_u32(a);
        if (h == 0) continue;
        CV(0x800DC720u, "i", "sound_handles_array_clear", 1, A(h));
        pp_st_u32(a, 0);
    }
    s32 p = 0;
    if (pp_ld_s16(NPL) > 0) {
        u32 ob = 0x803B25CCu;
        do {
            s32 q = (s8)p;
            u32 r = 0x803AF9A8u + 0xB00u * (u32)q;
            for (u32 o = 0; o != 0xB00u; o += 0x40) {
                s32 h = pp_ld_s32(r + o + 4);
                if (h == -1) continue;
                SND(h);
                pp_st_u32(r + o + 4, 0xFFFFFFFFu);
            }
            pp_st_u32(0x803B9B90u + 4u * (u32)q, 0);
            for (u32 k = 0; k < 8; k += 4) {
                s32 h = pp_ld_s32(ob + k);
                if (h == -1) continue;
                SND(h);
                pp_st_u32(ob + k, 0xFFFFFFFFu);
            }
            if (p <= 0) {
                u32 s0 = 0x803B2618u + 0x23Cu * (u32)p;
                for (u32 k = 0; k != 0x23Cu; k += 0x34, s0 += 0x34) {
                    s32 h = pp_ld_s16(s0);
                    if (h == -1) continue;
                    CV(0x80090254u, "i", "scene_node_release_one", 1, A((u32)h));
                    pp_st_u16(s0, 0xFFFFu);
                    pp_st_u16(s0 + 2, 0xFFFFu);
                }
                s32 h = pp_ld_s32(0x803B25C8u);
                if (h != -1) {
                    SND(h);
                    pp_st_u32(0x803B25C8u, 0xFFFFFFFFu);
                }
            }
            p++;
            ob += 8;
        } while (p < pp_ld_s16(NPL));
        p = 0;
    }
    if (pp_ld_u32(0x803B28ACu) != 0) {
        CV(0x800B358Cu, "i", "RemoveBlit", 1, A(pp_ld_u32(0x803B28ACu)));
        pp_st_u32(0x803B28ACu, 0);
    }
    CV(0x800B557Cu, "", "ambient_sounds_clear", 0);
    pp_st_f32(0x80154188u, 90.0f);
    pp_st_s16(0x80151AD0u, 1);
    CV(0x800A5A40u, "", "viewport_fullscreen_set", 0);
    CV(0x800A5B3Cu, "", "scene_reset", 0);
    if (pp_ld_s16(NPL) > 0) {
        u32 a = 0x803BA1D0u;
        do {
            CV(0x80091C04u, "i", "snd_free", 1, A(pp_ld_u32(a)));
            p++;
            a += 4;
        } while (p < pp_ld_s16(NPL));
    }
    pp_st_u8(0x803B28A8u, 0);
}

/* ---- 0x803A0498 ---------------------------------------------------------- */
/* the f32 at +0x20 of the data record of node n (node +0 -> data) */
static f32 tm(u32 n) { return pp_ld_f32(pp_ld_u32(n) + 0x20); }
/* data record d matches the venue / 0x80152570 */
static int here(u32 d) { return pp_ld_s8(VENUE) == pp_ld_s8(d + 8) && pp_ld_s8(F2570) == pp_ld_u8(d + 9); }
/* data record d is the profile's own (0x8008AD04 (d + 0xA, prof + 0x14) == 0, +0x18 / +0x1C equal) */
static int mine(u32 d, u32 prof)
{
    if (CI(0x8008AD04u, "ii", "strcmp", 2, A(d + 0xA), A(prof + 0x14)) != 0) return 0;
    if (pp_ld_u32(d + 0x18) != pp_ld_u32(prof + 0xC)) return 0;
    return pp_ld_u32(d + 0x1C) == pp_ld_u32(prof + 0x10);
}
/* fastest-first insert into slots 1..3 (from slot 3 down; the slots below
 * the insert point move down by one): 1 when inserted */
static int ins_down(u32 n, u32 d)
{
    for (s32 s0 = 3; s0 != 0; s0--) {
        u32 v = pp_ld_u32(SLOTS + 4u * (u32)s0);
        if (v != 0 && !(tm(v) < pp_ld_f32(d + 0x20))) continue;
        if (MIVG(n) == 0) continue;
        for (s32 i = 1; i < s0; i++) pp_st_u32(SLOTS + 4u * (u32)i, pp_ld_u32(SLOTS + 4u * (u32)i + 4));
        pp_st_u32(SLOTS + 4u * (u32)s0, n);
        return 1;
    }
    return 0;
}
/* slowest-last insert into slots 1..3 (from slot 1 up; the slots above move up) */
static int ins_up(u32 n, u32 d)
{
    for (s32 s0 = 1; s0 != 4; s0++) {
        u32 v = pp_ld_u32(SLOTS + 4u * (u32)s0);
        if (v != 0 && !(pp_ld_f32(d + 0x20) < tm(v))) continue;
        if (MIVG(n) == 0) continue;
        for (s32 i = 3; i > s0; i--) pp_st_u32(SLOTS + 4u * (u32)i, pp_ld_u32(SLOTS + 4u * (u32)i - 4));
        pp_st_u32(SLOTS + 4u * (u32)s0, n);
        return 1;
    }
    return 0;
}
/* the four neighbours of the best node b (frame words +0x54 / +0x58 faster,
 * +0x60 / +0x64 slower) */
static void neighbour(u32 fp, u32 n, u32 d, u32 b)
{
    f32 f0 = pp_ld_f32(d + 0x20);
    if (f0 < tm(b)) {
        u32 t8 = pp_ld_u32(fp + 0x58);
        if (t8 == 0 || tm(t8) < f0) {
            if (MIVG(n) == 0) return;
            pp_st_u32(fp + 0x54, pp_ld_u32(fp + 0x58));
            pp_st_u32(fp + 0x58, n);
            return;
        }
        u32 t6 = pp_ld_u32(fp + 0x54);
        if (t6 != 0 && !(tm(t6) < f0)) return;
        if (MIVG(n) == 0) return;
        pp_st_u32(fp + 0x54, n);
    } else {
        u32 t7 = pp_ld_u32(fp + 0x60);
        if (t7 == 0 || f0 < tm(t7)) {
            if (MIVG(n) == 0) return;
            pp_st_u32(fp + 0x64, pp_ld_u32(fp + 0x60));
            pp_st_u32(fp + 0x60, n);
            return;
        }
        u32 t8 = pp_ld_u32(fp + 0x64);
        if (t8 != 0 && !(f0 < tm(t8))) return;
        if (MIVG(n) == 0) return;
        pp_st_u32(fp + 0x64, n);
    }
}
void fe_car_ghosts(void)
{
    PP_FRAME_ROM(fp, 0x68);
    u32 prof = pp_ld_u32(pp_ld_u32(0x8014A160u));
    u32 best = 0;
    for (u32 a = SLOTS; a < SLOTS + 0x10; a += 4) pp_st_u32(a, 0);
    for (u32 a = fp + 0x54; a < fp + 0x68; a += 4) pp_st_u32(a, 0);
    for (u32 a = 0x803BA01Au; a != 0x803BA020u; a += 2) pp_st_u16(a, 0xFFFFu);
    if (pp_ld_s32(MODE) != 2) return;
    if (pp_ld_s8(0x801426ECu) == 0) {
        for (u32 n = pp_ld_u32(HEAD), nx; n != 0; n = nx) {
            u32 d = pp_ld_u32(n);
            nx = pp_ld_u32(d);
            if (!here(d) || !mine(d, prof)) continue;
            if (best != 0 && !(pp_ld_f32(d + 0x20) < tm(best))) continue;
            if (MIVG(n) != 0) best = n;
        }
        for (s32 k = 0; k != 3; k++) {
            u32 n = pp_ld_u32(SBASE) + 4u * (u32)k, d = pp_ld_u32(n);
            if (pp_ld_u32(d + 0x28) == 0 || !here(d) || !mine(d, prof)) continue;
            if (best != 0 && !(pp_ld_f32(d + 0x20) < tm(best))) continue;
            if (MIVG(n) != 0) best = n;
        }
        if (best == 0) {
            for (u32 n = pp_ld_u32(HEAD), nx; n != 0; n = nx) {
                u32 d = pp_ld_u32(n);
                nx = pp_ld_u32(d);
                if (here(d)) ins_down(n, d);
            }
            u32 lim = pp_ld_u32(SBASE) + 0xC;
            for (u32 n = pp_ld_u32(SBASE); n < lim; n += 4) {
                u32 d = pp_ld_u32(n);
                if (pp_ld_u32(d + 0x28) == 0 || !here(d)) continue;
                ins_down(n, d);
                lim = pp_ld_u32(SBASE) + 0xC;
            }
            for (s32 s0 = 1; s0 < 3; s0++) {
                u32 s1 = SLOTS + 4u * (u32)s0;
                if (pp_ld_u32(s1) != 0) continue;
                u32 v = pp_ld_u32(s1 + 4);
                if (v == 0) continue;
                pp_st_u32(s1, v);
                pp_st_u32(s1 + 4, 0);
                s0 = 0;
            }
        } else {
            pp_st_u32(fp + 0x5C, best);
            for (u32 n = pp_ld_u32(HEAD), nx; n != 0; n = nx) {
                u32 d = pp_ld_u32(n);
                nx = pp_ld_u32(d);
                if (!here(d) || n == best) continue;
                neighbour(fp, n, d, best);
            }
            u32 lim = pp_ld_u32(SBASE) + 0xC;
            for (u32 n = pp_ld_u32(SBASE); n < lim; n += 4) {
                u32 d = pp_ld_u32(n);
                if (pp_ld_u32(d + 0x28) == 0 || !here(d) || n == best) continue;
                neighbour(fp, n, d, best);
                lim = pp_ld_u32(SBASE) + 0xC;
            }
            s32 v0 = 1;
            if (pp_ld_u32(fp + 0x54) != 0) { pp_st_u32(SLOTS + 4, pp_ld_u32(fp + 0x54)); v0 = 2; }
            for (u32 o = 0x58; o != 0x68; o += 4) {
                u32 a0 = pp_ld_u32(fp + o);
                if (a0 == 0 || v0 >= 4) continue;
                pp_st_u32(SLOTS + 4u * (u32)v0, a0);
                v0++;
            }
        }
    } else {
        for (u32 n = pp_ld_u32(HEAD), nx; n != 0; n = nx) {
            u32 d = pp_ld_u32(n);
            nx = pp_ld_u32(d);
            if (here(d)) ins_up(n, d);
        }
        u32 lim = pp_ld_u32(SBASE) + 0xC;
        for (u32 n = pp_ld_u32(SBASE); n < lim; n += 4) {
            u32 d = pp_ld_u32(n);
            if (pp_ld_u32(d + 0x28) == 0 || !here(d)) continue;
            ins_up(n, d);
            lim = pp_ld_u32(SBASE) + 0xC;
        }
    }
    if (pp_ld_s8(ATTR) != 0) return;
    for (u32 a = SLOTS + 8; a != SLOTS + 0x10; a += 4) {
        u32 n = pp_ld_u32(a);
        if (n == 0) continue;
        CV(0x800CBE8Cu, "i", "menu_transition", 1, A(n));
        pp_st_u32(a, 0);
    }
}

/* ---- 0x8039D300 ---------------------------------------------------------- */
void fe_car_stat_factors(s32 p)
{
    u32 o = 13u * (u32)p;
    u32 a2 = 0x803B28C8u + 16u * (u32)pp_ld_s8(0x80110E85u + o + (u32)pp_ld_s8(0x803B9FD0u + (u32)p));
    u32 a3 = 0x803B2948u + 16u * (u32)pp_ld_s8(0x80111049u + o + (u32)pp_ld_s8(0x803B9FD0u + (u32)p));
    u32 t0 = 0x803B2978u + 16u * (u32)pp_ld_s8(0x8011108Du + o + (u32)pp_ld_s8(0x803B9FD0u + (u32)p));
    u32 t1 = 0x803B2A08u + 16u * (u32)pp_ld_s8(0x801111A9u + o + (u32)pp_ld_s8(0x803B9FD0u + (u32)p));
    u32 t2 = 0x803B2A58u + 16u * (u32)pp_ld_s8(0x8011123Du + o + (u32)pp_ld_s8(0x803B9FD0u + (u32)p));
    u32 out = 0x803BA190u + 16u * (u32)p;
    for (s32 i = 0; i < 4; i++) {
        u32 k = 4u * (u32)i;
        f32 v = pp_ld_f32(a2 + k) * pp_ld_f32(a3 + k);
        pp_st_f32(out + k, v * pp_ld_f32(t0 + k));
        pp_st_f32(out + k, pp_ld_f32(out + k) * pp_ld_f32(t1 + k));
        pp_st_f32(out + k, pp_ld_f32(out + k) * pp_ld_f32(t2 + k));
    }
}

/* ---- 0x8039D494 ---------------------------------------------------------- */
s32 fe_car_row_ok(s32 k, s32 p)
{
    s32 v = 1;
    if ((k == 13 || k == 14) && pp_ld_s8(0x801407D0u) == 0) v = 0;
    if (pp_ld_s8(ATTR) == 0) {
        if (k == 11) {
            s32 venue = pp_ld_s8(VENUE);
            if (venue >= 0 && venue < 6) v = 0;
        }
        if (k == 0x11 || k == 0x12) v = 0;
    }
    if (pp_ld_u32(0x803AF980u) == 0) {
        if (k == 0x10) v = 0;
        else if (k == 0x11 || k == 0x12) v = 0;
    }
    if (k == 6) {
        s32 m = pp_ld_s32(MODE);
        if (m == 2 || m == 6) v = 0;
    }
    if ((k == 7 || k == 8 || k == 9) && pp_ld_s32(MODE) == 6 && pp_ld_s16(0x801164BEu) == 0) v = 0;
    if (k == 7 && !(pp_ld_s8(0x803B3020u + (u32)pp_ld_s8(0x803B9FD0u + (u32)p)) & 1)) v = 0;
    if (k == 8 && !(pp_ld_s8(0x803B3020u + (u32)pp_ld_s8(0x803B9FD0u + (u32)p)) & 2)) v = 0;
    if (k == 9 && !(pp_ld_s8(0x803B3020u + (u32)pp_ld_s8(0x803B9FD0u + (u32)p)) & 4)) v = 0;
    if (k == 10 && pp_ld_s32(MODE) != 6) v = 0;
    if ((k == 0x10 || k == 0x11 || k == 0x12) && pp_ld_s32(MODE) != 2) v = 0;
    if (k == 12 || k == 15) v = 0;
    return v;
}

/* ---- 0x8039E3BC (player in t4) -------------------------------------------- */
void fe_car_rows_build(s32 p)
{
    PP_FRAME_ROM(fp, 0x18); (void)fp;
    u32 t3 = 0x803BA050u + 4u * (u32)p;
    pp_st_u32(t3, 0);
    for (s32 k = 0; k != 0x13; k++) {
        if (CI(0x8039D494u, "ii", "fe_car_row_ok", 2, A((u32)k), A((u32)p)) == 0) continue;
        u32 n = pp_ld_u32(t3);
        pp_st_u32(0x803BA060u + 0x4Cu * (u32)p + 4u * n, (u32)k);
        pp_st_u32(t3, n + 1);
    }
}

/* ---- 0x8039FF04 (player: the byte at the caller's sp + 3) ------------------ */
#define SMAT 0x8011418Cu
static void ident(u32 dst) { CI(0x80007C68u, "iii", "memcpy", 3, A(dst), A(SMAT), A(0x24)); }
static s32 lang1(void) { return (s8)(pp_ld_u8(LANG) - 1); }
static u32 text(u32 fp, u32 id)
{
    return CI(0x800B24ECu, "iiiii", "MBOX_FindTexture_Err", 5, A(id), A(fp + 0x46), A(0), A((u32)lang1()), A(1));
}
static void scale(u32 a, f32 f20)
{
    f32 f0 = 1.0f / pp_ld_f32(0x803B3060u);
    f32 x = pp_ld_f32(a) * f0, y = pp_ld_f32(a + 4) * f0, z = f20 * f0;
    pp_st_f32(a, x);
    pp_st_f32(a + 4, y);
    pp_st_f32(a + 8, z);
}
void fe_car_rows_setup(void)
{
    PP_FRAME_ROM(fp, 0x50);
    pp_st_u32(fp + 0x4C, pp_ld_u32(0x803B305Cu));
    if (pp_ld_s16(0x80151AD0u) == 1) pp_st_f32(0x803B3060u, 1.0f);
    s32 p = pp_ld_s8(fp + 0x53);
    u32 s0 = 0x803AF9A8u + 0xB00u * (u32)p;
    for (u32 o = 0; o != 0xB00u; o += 0x40, s0 += 0x40) {
        if (pp_ld_s32(s0 + 4) != -1) continue;
        u32 s1 = s0 + 0xC;
        u32 s3 = 1u << ((u32)pp_ld_s8(fp + 0x53) & 31);
        ident(s1);
        s32 l = lang1();
        u32 str = CI(0x80092E2Cu, "iiii", "string_copy_format", 4, A(pp_ld_u32(0x803AF984u + 4u * pp_ld_u32(s0))), A(0), A((u32)l), A(1));
        u32 v1 = pp_ld_u32(s0), a3 = v1 == 0 || v1 == 1 || v1 == 2 ? 0x42000u : 0;
        u32 h = CI(0x8008E398u, "iiii", "sign_extend_call", 4, A(str), A(s1), A(0xFFFFFFFFu), A(a3));
        pp_st_u32(s0 + 4, h);
        CV(0x8008E06Cu, "ii", "scene_node_color_set", 2, A((u32)(s32)(s16)h), A(fp + 0x4C));
        CV(0x8008AE8Cu, "iii", "scene_node_hide", 3, A(pp_ld_u32(s0 + 4)), A(1), A(15));
        CV(0x8008B0D8u, "iii", "scene_node_show", 3, A(pp_ld_u32(s0 + 4)), A(0), A(s3));
    }
    u32 v = text(fp, 0x803B8630u);
    p = pp_ld_s8(fp + 0x53);
    s0 = 0x803AF9A8u + 0xB00u * (u32)p;
    CV(0x8008D870u, "iii", "scene_node_tex_set", 3, A((u32)(s32)pp_ld_s16(s0 + 0x986)), A(v), A(0xFFFFFFFFu));
    ident(s0 + 0x98C);
    f32 f22 = pp_ld_f32(0x803B96F8u);
    CV(0x800B5898u, "fi", "mat3_tilt_x", 2, pp_af(f22), A(s0 + 0x98C));
    pp_st_f32(s0 + 0x9B0, 0.0f);
    pp_st_f32(s0 + 0x9B4, pp_ld_s16(0x80151AD0u) >= 2 ? 105.0f : 115.0f);
    {
        f32 f0 = 1.0f / pp_ld_f32(0x803B3060u);
        f32 x = pp_ld_f32(s0 + 0x9B0) * f0, y = pp_ld_f32(s0 + 0x9B4) * f0;
        pp_st_f32(s0 + 0x9B0, x);
        pp_st_f32(s0 + 0x9B4, y);
        pp_st_f32(s0 + 0x9B8, 200.0f * f0);
    }
    if (pp_ld_s32(MODE) == 2) CV(0x8008B0D8u, "iii", "scene_node_show", 3, A(pp_ld_u32(s0 + 0x984)), A(0), A(15));
    v = text(fp, 0x803B8640u);
    CV(0x8008D870u, "iii", "scene_node_tex_set", 3, A((u32)(s32)pp_ld_s16(s0 + 0x9C6)), A(v), A(0xFFFFFFFFu));
    v = text(fp, 0x803B8648u);
    CV(0x8008D870u, "iii", "scene_node_tex_set", 3, A((u32)(s32)pp_ld_s16(s0 + 0xA06)), A(v), A(0xFFFFFFFFu));
    ident(s0 + 0xA0C);
    CV(0x800B5898u, "fi", "mat3_tilt_x", 2, pp_af(f22), A(s0 + 0xA0C));
    pp_st_f32(s0 + 0xA30, pp_ld_f32(0x803B96FCu));
    f32 f24, f26;
    if (pp_ld_s16(0x80151AD0u) >= 2) {
        f24 = pp_ld_f32(0x803B9700u);
        pp_st_f32(s0 + 0xA34, f24);
        f26 = pp_ld_f32(0x803B9704u);
    } else {
        f26 = pp_ld_f32(0x803B9708u);
        pp_st_f32(s0 + 0xA34, f26);
        f24 = pp_ld_f32(0x803B970Cu);
    }
    const f32 f20 = 100.0f;
    pp_st_f32(s0 + 0xA38, f20);
    CV(0x8008B32Cu, "iif", "mat3_scale", 3, A(s0 + 0xA0C), A(s0 + 0xA0C), pp_af(0.5f));
    ident(s0 + 0xA4C);
    CV(0x800B5898u, "fi", "mat3_tilt_x", 2, pp_af(f22), A(s0 + 0xA4C));
    CV(0x800B5940u, "fi", "mat3_turn_z", 2, pp_af(pp_ld_f32(0x803B9710u)), A(s0 + 0xA4C));
    pp_st_f32(s0 + 0xA70, pp_ld_f32(0x803B9714u));
    pp_st_f32(s0 + 0xA74, pp_ld_s16(0x80151AD0u) >= 2 ? f24 : f26);
    pp_st_f32(s0 + 0xA78, f20);
    v = text(fp, 0x803B864Cu);
    CV(0x8008D870u, "iii", "scene_node_tex_set", 3, A((u32)(s32)pp_ld_s16(s0 + 0xA86)), A(v), A(0xFFFFFFFFu));
    ident(s0 + 0xA8C);
    CV(0x800B5898u, "fi", "mat3_tilt_x", 2, pp_af(f22), A(s0 + 0xA8C));
    pp_st_f32(s0 + 0xAB0, pp_ld_f32(0x803B9718u));
    pp_st_f32(s0 + 0xAB4, pp_ld_s16(0x80151AD0u) < 2 ? f26 : f24);
    scale(s0 + 0xAB0, f20);
    CV(0x8008B32Cu, "iif", "mat3_scale", 3, A(s0 + 0xA8C), A(s0 + 0xA8C), pp_af(0.5f));
    ident(s0 + 0xACC);
    CV(0x800B5898u, "fi", "mat3_tilt_x", 2, pp_af(f22), A(s0 + 0xACC));
    pp_st_f32(s0 + 0xAF0, pp_ld_f32(0x803B971Cu));
    pp_st_f32(s0 + 0xAF4, pp_ld_s16(0x80151AD0u) < 2 ? f26 : f24);
    scale(s0 + 0xAF0, f20);
    p = pp_ld_s8(fp + 0x53);
    pp_st_u32(0x803B9B90u + 4u * (u32)p, 1);
    pp_st_u32(0x803B9BA0u + 4u * (u32)p, 1);
    CV(0x800B82C8u, "", "particle_velocity_set", 0);
}

/* ---- 0x8039E200 (s1 = cursor, s2 = step; returns the new cursor) ---------- */
s32 fe_car_ghost_next(u32 s1, s32 d)
{
    PP_FRAME_ROM(fp, 0x18);
    pp_st_u32(fp + 0x1C, (u32)d);
    s32 s2 = (s8)d;
    if (s1 == 0) {
        if (s2 > 0) s1 = pp_ld_u32(0x80152028u);
        else s1 = pp_ld_u32(SBASE) + 8;
    }
    while (s1 != 0) {
        u32 a0 = pp_ld_u32(s1), s0;
        s32 venue = pp_ld_s8(VENUE);
        if (s2 > 0) s0 = pp_ld_u32(a0);
        else {
            u32 v0 = pp_ld_u32(0x80152028u);
            if (s1 == v0) s0 = 0;
            else {
                s0 = v0;
                while (s0 != 0) {
                    u32 nx = pp_ld_u32(pp_ld_u32(s0));
                    if (s1 == nx) break;
                    s0 = nx;
                }
            }
        }
        if (venue == pp_ld_s8(a0 + 8) && pp_ld_s8(F2570) == pp_ld_u8(a0 + 9)
            && s1 != pp_ld_u32(SLOTS + 4) && s1 != pp_ld_u32(SLOTS + 8) && s1 != pp_ld_u32(SLOTS + 0xC)) {
            u32 t9;
            if (pp_ld_u32(a0 + 4) == 0) t9 = pp_ld_u32(a0 + 0x24);
            else if (MIVG(s1) == 0) goto next;
            else t9 = pp_ld_u32(pp_ld_u32(s1) + 0x24);
            if (t9 != 0) return (s32)s1;
        }
    next:
        if (s0 == 0) {
            u32 v0 = pp_ld_u32(SBASE);
            if (s1 == v0) s0 = s2 > 0 ? v0 + 4 : pp_ld_u32(0x8015202Cu);
            else if (s1 == v0 + 4) s0 = s2 > 0 ? v0 + 8 : v0;
            else if (s1 == v0 + 8) { if (s2 < 0) s0 = v0 + 4; }
            else if (s2 > 0) s0 = v0;
        }
        s1 = s0;
    }
    return (s32)s1;
}

/* ---- 0x8039156C ---------------------------------------------------------- */
void fe_car_slots_reset(void)
{
    u32 v1 = 0x80153E88u;
    for (s32 v0 = 0; v0 < 13; v0++, v1 += 8) pp_st_u8(v1 + 1, (u8)v0);
    for (u32 r = 0x803BA230u; r != 0x803BA2F0u; r += 0x30) {
        for (u32 k = 0xC; k != 0x3C; k += 0xC) {
            u32 q = r + k % 0x30;
            pp_st_u32(q, 0xFFFFFFFFu);
            pp_st_u8(q + 5, 0xFF);
            pp_st_u8(q + 4, 0);
        }
    }
}

/* ---- 0x80391470 ---------------------------------------------------------- */
static void rec18(u32 r)
{
    pp_st_u8(r + 0, 0);
    pp_st_u8(r + 1, 1);
    pp_st_u8(r + 2, 0);
    pp_st_u32(r + 4, 0xFFFFFFFFu);
    pp_st_u8(r + 3, 0);
    pp_st_u8(r + 8, 0xFF);
    pp_st_u8(r + 9, 0xFF);
    pp_st_u8(r + 10, 0xFF);
    pp_st_u32(r + 12, 0xFFFFFFFFu);
    pp_st_f32(r + 16, -1.0f);
    pp_st_f32(r + 20, -1.0f);
}
void fe_car_models_reset(void)
{
    u32 v1 = 0x803BA2F0u;
    for (u32 a0 = 0x8013FE90u; a0 != 0x8013FEC4u; v1 += 0x60) {
        a0 += 4;
        rec18(v1 + 0x18);
        pp_st_u8(a0 - 3, 0);
        rec18(v1 + 0x30);
        pp_st_u8(a0 - 2, 0);
        rec18(v1 + 0x48);
        pp_st_u8(a0 - 1, 0);
        rec18(v1);
        pp_st_u8(a0 - 4, 0);
    }
}

/* ---- 0x8039D6A4 (player in fp) ------------------------------------------- */
#define FT  0x8002EB94u              /* f32 frame step */
#define CAM 0x803B25ACu              /* f32 camera scale (f18) */
static f32 fabs32(f32 x) { u32 u; memcpy(&u, &x, 4); u &= 0x7FFFFFFFu; memcpy(&x, &u, 4); return x; }
/* the alpha of a row record from its scroll position y (window f14 .. f0, fade width f2) */
static u8 fade(f32 y, f32 f14, f32 f0, f32 f2)
{
    if (f14 < y) return pp_f2i_u8(255.0f - (y - f14) * 255.0f / f2);
    if (y < f0) return pp_f2i_u8(255.0f - (f0 - y) * 255.0f / f2);
    return 0xFF;
}
void fe_car_rows_update(s32 p)
{
    PP_FRAME_ROM(fp, 0x98);
    pp_st_u32(fp + 0x98, (u32)p);
    p = (s8)p;
    u32 v1 = 4u * (u32)p;
    pp_st_u8(fp + 0x7F, 1);
    pp_st_u32(fp + 0x6C, pp_ld_u32(0x803B3064u));
    if (pp_ld_u32(0x803B9B90u + v1) == 0) return;
    f32 f20;
    {
        f32 f14 = pp_ld_f32(0x803B25B8u);
        f32 f2 = (f32)(pp_ld_s32(0x803BA050u + v1) - 1);
        f32 f4 = pp_ld_f32(0x803B25BCu), f12 = pp_ld_f32(0x803B25B0u), f18 = pp_ld_f32(CAM);
        f32 f0 = f14 - f4;
        u32 cur = 0x803B28B8u + v1;
        pp_st_u32(fp + 0x4C, cur);
        if (f0 < f2 * f12 * f18) f20 = f14 - (f32)pp_ld_s32(cur) * f0 / f2;
        else f20 = f14 - (f32)pp_ld_s32(cur) * f12 * f18;
    }
    u32 ob = 0x803AF9A8u + 0xB00u * (u32)p;
    pp_st_u32(fp + 0x58, ob);
    pp_st_u32(fp + 0x64, v1);
    CI(0x80007C68u, "iii", "memcpy", 3, A(fp + 0x88), A(ob + 0x9F0), A(0xC));
    {
        f32 f2 = pp_ld_f32(0x803B9610u);
        pp_st_f32(ob + 0x9C8, pp_ld_f32(ob + 0x9C8) + f2 * pp_ld_f32(FT));
        f32 f0 = pp_ld_f32(ob + 0x9C8);
        if (f2 < f0) pp_st_f32(ob + 0x9C8, f0 - f2);
    }
    f32 f18;
    u32 a3 = 0x803B9BA0u + v1;
    {
        f32 f0 = pp_ld_f32(0x803B25C4u), f2 = pp_ld_f32(0x803B25C0u), f4 = pp_ld_f32(0x803B25B4u);
        f18 = pp_ld_f32(CAM);
        f32 f8 = f4 * f0, g4 = -170.0f * f18, f6 = f20 * f0;
        pp_st_f32(ob + 0x9F8, f0);
        pp_st_f32(ob + 0x9F0, f8 / f2 + g4);
        pp_st_f32(ob + 0x9F4, f6 / f2);
    }
    if (pp_ld_u32(a3) == 0) {
        /* the camera height eases towards its target: step 0x803BA200[p] */
        f32 f22 = pp_ld_f32(fp + 0x8C), f16 = pp_ld_f32(ob + 0x9F4);
        f32 f12 = fabs32(f16 - f22);
        u32 v0 = 0x803BA200u + v1;
        f32 f2 = pp_ld_f32(v0);
        if (f2 < f12 * 60.0f * f18 / 10.0f) {
            f32 g2 = f12 * 60.0f * f18 / 10.0f, f14 = 540.0f * f18, f0 = 180.0f * f18;
            pp_st_f32(v0, g2);
            if (!(g2 < f14)) pp_st_f32(v0, f14);
            else pp_st_f32(v0, pp_ld_f32(v0));
            f2 = pp_ld_f32(v0);
            if (f0 < f2) pp_st_f32(v0, f2);
            else pp_st_f32(v0, f0);
            f2 = pp_ld_f32(v0);
        }
        if (f2 * pp_ld_f32(FT) + f22 < f16) pp_st_f32(ob + 0x9F4, f2 * pp_ld_f32(FT) + f22);
        else if (f16 < f22 - f2 * pp_ld_f32(FT)) pp_st_f32(ob + 0x9F4, f22 - f2 * pp_ld_f32(FT));
        else pp_st_f32(v0, 180.0f * f18);
    }
    pp_st_u32(fp + 0x54, a3);
    CV(0x8008B32Cu, "iif", "mat3_scale", 3, A(SMAT), A(ob + 0x9CC), pp_af(f18 * pp_ld_f32(0x803B9614u)));
    CV(0x800B5940u, "fi", "mat3_turn_z", 2, pp_af(pp_ld_f32(pp_ld_u32(fp + 0x58) + 0x9C8)), A(ob + 0x9CC));
    f32 f30 = pp_ld_f32(0x803B9618u);
    CV(0x800B5898u, "fi", "mat3_tilt_x", 2, pp_af(f30), A(ob + 0x9CC));
    f32 f24 = (f32)pp_ld_s32(pp_ld_u32(fp + 0x4C)) * pp_ld_f32(0x803B25B0u) * pp_ld_f32(CAM) + f20;
    pp_st_u32(fp + 0x48, 0x803BA060u + 0x4Cu * (u32)p);
    const f32 f28 = 0.0f;
    f32 f26 = pp_ld_f32(0x803B961Cu);
    pp_st_u32(fp + 0x28, 0x803BA028u + (u32)p);
    u32 s0 = ob;
    for (s32 s2 = 0; s2 != 0x13; s2++, s0 += 0x40) {
        /* the row's highlight +8: rises towards f26 on the cursor's row kind, falls to 0 elsewhere */
        u32 kind = pp_ld_u32(pp_ld_u32(fp + 0x48) + 4u * pp_ld_u32(pp_ld_u32(fp + 0x4C)));
        f32 f0 = pp_ld_f32(s0 + 8);
        if ((u32)s2 == kind) {
            if (f0 < f26) {
                pp_st_f32(s0 + 8, f0 + pp_ld_f32(0x803B9620u) * pp_ld_f32(FT));
                f0 = pp_ld_f32(s0 + 8);
            }
            if (f26 < f0) pp_st_f32(s0 + 8, f26);
            if (pp_ld_u32(pp_ld_u32(fp + 0x54)) != 0) pp_st_f32(s0 + 8, f26);
        } else {
            if (f28 < f0) {
                pp_st_f32(s0 + 8, f0 - pp_ld_f32(0x803B9624u) * pp_ld_f32(FT));
                f0 = pp_ld_f32(s0 + 8);
            }
            if (f0 < f28) pp_st_f32(s0 + 8, f28);
            if (pp_ld_u32(pp_ld_u32(fp + 0x54)) != 0) pp_st_f32(s0 + 8, f28);
        }
        CI(0x80007C68u, "iii", "memcpy", 3, A(fp + 0x88), A(s0 + 0x30), A(0xC));
        f20 = pp_ld_f32(0x803B25B4u);
        f18 = pp_ld_f32(CAM);
        pp_st_f32(s0 + 0x34, f24);
        pp_st_f32(s0 + 0x30, -120.0f * f18 + f20);
        pp_st_f32(s0 + 0x38, pp_ld_f32(0x803B25C0u));
        if (pp_ld_u32(pp_ld_u32(fp + 0x54)) == 0) {
            /* the row's y eases towards its slot: step 0x803BA210[p] */
            f32 f22 = pp_ld_f32(fp + 0x8C), f12 = pp_ld_f32(s0 + 0x34);
            f32 f16 = fabs32(f12 - f22);
            u32 v0 = 0x803BA210u + pp_ld_u32(fp + 0x64);
            f32 f2 = pp_ld_f32(v0);
            if (f2 < f16 * 60.0f / 10.0f) {
                f32 f14 = 540.0f * f18, g2 = f16 * 60.0f / 10.0f, g0 = 180.0f * f18;
                pp_st_f32(v0, g2);
                if (!(g2 < f14)) pp_st_f32(v0, f14);
                else pp_st_f32(v0, pp_ld_f32(v0));
                f2 = pp_ld_f32(v0);
                if (g0 < f2) pp_st_f32(v0, f2);
                else pp_st_f32(v0, g0);
                f2 = pp_ld_f32(v0);
            }
            if (f2 * pp_ld_f32(FT) + f22 < f12) {
                pp_st_u8(fp + 0x7F, 0);
                pp_st_f32(s0 + 0x34, f2 * pp_ld_f32(FT) + f22);
            } else if (f12 < f22 - f2 * pp_ld_f32(FT)) {
                pp_st_u8(fp + 0x7F, 0);
                pp_st_f32(s0 + 0x34, f22 - f2 * pp_ld_f32(FT));
            }
        }
        {
            f32 y = pp_ld_f32(s0 + 0x34), z = pp_ld_f32(s0 + 0x38);
            pp_st_f32(s0 + 0x4F4, y);
            pp_st_f32(s0 + 0x4F8, z);
            pp_st_f32(s0 + 0x4F0, 120.0f * f18 + f20);
            pp_st_f32(s0 + 0x4C8, pp_ld_f32(s0 + 8));
        }
        CV(0x8008B32Cu, "iif", "mat3_scale", 3, A(SMAT), A(s0 + 0xC), pp_af(f18));
        CV(0x8008B32Cu, "iif", "mat3_scale", 3, A(SMAT), A(s0 + 0x4CC), pp_af(pp_ld_f32(CAM)));
        CV(0x800B5898u, "fi", "mat3_tilt_x", 2, pp_af(pp_ld_f32(s0 + 8) - f30), A(s0 + 0xC));
        CV(0x800B5898u, "fi", "mat3_tilt_x", 2, pp_af(pp_ld_f32(s0 + 0x4C8) - f30), A(s0 + 0x4CC));
        u32 s1;
        if (f30 < pp_ld_f32(s0 + 8))
            s1 = CI(0x800B24ECu, "iiiii", "MBOX_FindTexture_Err", 5, A(0x803B8650u), A(fp + 0x72), A(0), A((u32)lang1()), A(1));
        else
            s1 = CI(0x800B24ECu, "iiiii", "MBOX_FindTexture_Err", 5, A(0x803B8660u), A(fp + 0x72), A(0), A((u32)lang1()), A(1));
        CV(0x8008D870u, "iii", "scene_node_tex_set", 3, A((u32)(s32)pp_ld_s16(s0 + 6)), A(s1), A(0xFFFFFFFFu));
        CV(0x8008D870u, "iii", "scene_node_tex_set", 3, A((u32)(s32)pp_ld_s16(s0 + 0x4C6)), A(s1), A(0xFFFFFFFFu));
        {
            /* the row's alpha +0x3C: 0 outside the window, faded over one row at its edges */
            f32 f14 = pp_ld_f32(0x803B25B8u);
            f32 f2 = pp_ld_f32(0x803B25B0u) * pp_ld_f32(CAM);
            f32 y = pp_ld_f32(s0 + 0x34);
            if (f14 + f2 < y) pp_st_u8(s0 + 0x3C, 0);
            else {
                f32 g0 = pp_ld_f32(0x803B25BCu);
                if (y < g0 - f2) pp_st_u8(s0 + 0x3C, 0);
                else pp_st_u8(s0 + 0x3C, fade(y, f14, g0, f2));
            }
        }
        if (CI(0x8039D494u, "ii", "fe_car_row_ok", 2, A((u32)s2), A((u32)p)) == 0) pp_st_u8(s0 + 0x3C, 0);
        {
            u8 al = pp_ld_u8(s0 + 0x3C);
            pp_st_u8(fp + 0x6F, al);
            pp_st_u8(s0 + 0x4FC, al);
        }
        CV(0x8008E06Cu, "ii", "scene_node_color_set", 2, A((u32)(s32)pp_ld_s16(s0 + 6)), A(fp + 0x6C));
        CV(0x8008E06Cu, "ii", "scene_node_color_set", 2, A((u32)(s32)pp_ld_s16(s0 + 0x4C6)), A(fp + 0x6C));
        if (CI(0x8039D494u, "ii", "fe_car_row_ok", 2, A((u32)s2), A((u32)p)) == 0) {
            CV(0x8008AE8Cu, "iii", "scene_node_hide", 3, A(pp_ld_u32(s0 + 4)), A(1), A(15));
            CV(0x8008AE8Cu, "iii", "scene_node_hide", 3, A(pp_ld_u32(s0 + 0x4C4)), A(1), A(15));
            continue;
        }
        if (pp_ld_u8(s0 + 0x3C) == 0 || pp_ld_s8(pp_ld_u32(fp + 0x28)) == 1) {
            CV(0x8008AE8Cu, "iii", "scene_node_hide", 3, A(pp_ld_u32(s0 + 4)), A(1), A(15));
            CV(0x8008AE8Cu, "iii", "scene_node_hide", 3, A(pp_ld_u32(s0 + 0x4C4)), A(1), A(15));
        } else {
            u32 s1m = 1u << ((u32)p & 31);
            CV(0x8008B0D8u, "iii", "scene_node_show", 3, A(pp_ld_u32(s0 + 4)), A(0), A(s1m));
            CV(0x8008B0D8u, "iii", "scene_node_show", 3, A(pp_ld_u32(s0 + 0x4C4)), A(0), A(s1m));
        }
        f24 = f24 - pp_ld_f32(0x803B25B0u) * pp_ld_f32(CAM);
    }
    if (pp_ld_s8(pp_ld_u32(fp + 0x28)) == 1) {
        CV(0x8008AE8Cu, "iii", "scene_node_hide", 3, A(pp_ld_u32(pp_ld_u32(fp + 0x58) + 0xA04)), A(1), A(15));
        CV(0x8008AE8Cu, "iii", "scene_node_hide", 3, A(pp_ld_u32(pp_ld_u32(fp + 0x58) + 0xA44)), A(1), A(15));
        pp_st_f32(pp_ld_u32(fp + 0x58) + 0x9F8, 2000.0f);
    } else {
        u32 s1m = 1u << ((u32)p & 31);
        CV(0x8008B0D8u, "iii", "scene_node_show", 3, A(pp_ld_u32(pp_ld_u32(fp + 0x58) + 0xA04)), A(0), A(s1m));
        CV(0x8008B0D8u, "iii", "scene_node_show", 3, A(pp_ld_u32(pp_ld_u32(fp + 0x58) + 0xA44)), A(0), A(s1m));
    }
    if (pp_ld_s8(0x803BA02Cu) == 1) {
        CV(0x8008AE8Cu, "iii", "scene_node_hide", 3, A(pp_ld_u32(pp_ld_u32(fp + 0x58) + 0xA84)), A(1), A(15));
        CV(0x8008AE8Cu, "iii", "scene_node_hide", 3, A(pp_ld_u32(pp_ld_u32(fp + 0x58) + 0xAC4)), A(1), A(15));
    } else {
        u32 s1m = 1u << ((u32)p & 31);
        CV(0x8008B0D8u, "iii", "scene_node_show", 3, A(pp_ld_u32(pp_ld_u32(fp + 0x58) + 0xA84)), A(0), A(s1m));
        CV(0x8008B0D8u, "iii", "scene_node_show", 3, A(pp_ld_u32(pp_ld_u32(fp + 0x58) + 0xAC4)), A(0), A(s1m));
    }
    if (pp_ld_s8(fp + 0x7F) == 1) pp_st_f32(0x803BA210u + pp_ld_u32(fp + 0x64), f28);
    pp_st_u32(pp_ld_u32(fp + 0x54), 0);
}

/* ---- dispatch entries (image A) ------------------------------------------- */
#define RET0 PPRet r; memset(&r, 0, sizeof r)
static PPRet t_leave(const PPArg *a) { RET0; (void)a; fe_car_leave(); return r; }
static PPRet t_0498(const PPArg *a) { RET0; (void)a; fe_car_ghosts(); return r; }
static PPRet t_d300(const PPArg *a) { RET0; fe_car_stat_factors((s32)a[0].v.i); return r; }
static PPRet t_d494(const PPArg *a) { RET0; r.i = (u32)fe_car_row_ok((s32)a[0].v.i, (s32)a[1].v.i); return r; }
static PPRet t_e3bc(const PPArg *a) { RET0; fe_car_rows_build((s32)a[0].v.i); return r; }
static PPRet t_ff04(const PPArg *a) { RET0; (void)a; fe_car_rows_setup(); return r; }
static PPRet t_e200(const PPArg *a) { RET0; r.i = (u32)fe_car_ghost_next(a[0].v.i, (s32)a[1].v.i); return r; }
static PPRet t_156c(const PPArg *a) { RET0; (void)a; fe_car_slots_reset(); return r; }
static PPRet t_1470(const PPArg *a) { RET0; (void)a; fe_car_models_reset(); return r; }
static PPRet t_d6a4(const PPArg *a) { RET0; fe_car_rows_update((s32)a[0].v.i); return r; }
static const PPPortInfo e_leave = { "fe_car_leave", 0x8039D05Cu, "", 'v', 32, t_leave, 'A' };
static const PPPortInfo e_0498 = { "fe_car_ghosts", 0x803A0498u, "", 'v', 32, t_0498, 'A' };
static const PPPortInfo e_d300 = { "fe_car_stat_factors", 0x8039D300u, "i", 'v', 32, t_d300, 'A' };
static const PPPortInfo e_d494 = { "fe_car_row_ok", 0x8039D494u, "ii", 'i', 32, t_d494, 'A' };
static const PPPortInfo e_e3bc = { "fe_car_rows_build", 0x8039E3BCu, "i", 'v', 32, t_e3bc, 'A' };
static const PPPortInfo e_ff04 = { "fe_car_rows_setup", 0x8039FF04u, "", 'v', 32, t_ff04, 'A' };
static const PPPortInfo e_e200 = { "fe_car_ghost_next", 0x8039E200u, "ii", 'i', 32, t_e200, 'A' };
static const PPPortInfo e_156c = { "fe_car_slots_reset", 0x8039156Cu, "", 'v', 32, t_156c, 'A' };
static const PPPortInfo e_1470 = { "fe_car_models_reset", 0x80391470u, "", 'v', 32, t_1470, 'A' };
static const PPPortInfo e_d6a4 = { "fe_car_rows_update", 0x8039D6A4u, "i", 'v', 32, t_d6a4, 'A' };
const PPPortInfo *const fe10_carfns1_entries[] = { &e_leave, &e_0498, &e_d300, &e_d494, &e_e3bc, &e_ff04, &e_e200,
                                                   &e_156c, &e_1470, &e_d6a4, NULL };

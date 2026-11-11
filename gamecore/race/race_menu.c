/* gamecore/race/race_menu.c — the outputs of SELECT TRACK and car select, as
 * the ROM's own menu code leaves them (snapfree lane, docs/075 sec. 2).
 *
 * LABELLED SCAFFOLDING (docs/056 sec. 9: "interim stand-ins are allowed only as
 * labelled scaffolding with a tracked removal item"). The front-end overlay's
 * SELECT TRACK handler 0x8038E5DC and car-select handler 0x803A1EAC (with its
 * set-up 0x803A0FD8) are not ported yet (front-end lane, docs/072 sec. 5). Until
 * they are, the standalone start (Rush2049-Mac gcb_standalone_*) runs the game's
 * real title / main menu / players screen / SELECT MODE C code, and at SELECT
 * TRACK writes what those two screens would leave, statement for statement from
 * the ROM code named below, with every value computed by the game's own
 * (ported) helpers from the mirror. Removal item: docs/075 sec. 6 — delete this
 * file when 0x8038E5DC / 0x803A0FD8 / 0x803A1EAC run as C in the boot.
 *
 * SELECT TRACK (cursor on venue v): the screen keeps the chosen venue in three
 * main-image bytes (the overlay's own copies 0x803BA84C / 0x803BAC78 /
 * 0x803BAC90 die with the overlay): u8 0x8013A074, s8 0x801427A0, s8 0x8014978C
 * (the race load reads 0x8014978C: 0x800FB2C8, 0x800BB9B0, 0x800F6AB8).
 *
 * Car select, set-up 0x803A0FD8, per human player p (record R = 0x8014A118 +
 * 0x4C p, profile P = *(R + 0x48), set by the players screen), loop
 * 0x803A17B4..0x803A1ACC over the 13 cars c, option k of car c from the profile
 * by 0x800CDA60(P, c, k), into the player's rows (row p + 1 of 13 bytes; row 0
 * = the defaults) of:
 *   k 0 0x8011103C   k 1 0x80111080 (*)   k 2 0x8011119C (*)   k 3 0x80111230 (*)
 *   k 4 0x8011128C (game mode != 4 and >= 2 -> 1)
 *   k 5 0x80111604   k 6 0x80111648   k 7 0x8011168C   k 8 0x8011157C
 *   k 9 0x801115C0   k10 / k11 f32 rows (52 bytes) 0x801112DC / 0x801113E0 as
 *   (f32)v / 100.0 + 0.75; if s8 0x801407D0 == 0 both f32 are replaced by row
 *   0's entry of car c.
 *   (*) unlock fix-up: while the check (k1 0x800F7604, k2 0x800F75D0, k3
 *   0x800F75B0; (player, value)) fails the value is decremented; below 0 it
 *   becomes 0 and the search stops; then 0x800C7578(P, c, k, value) writes it
 *   back to the profile.
 * Car select confirm (A, 0x803A24F0..0x803A25F0) for player p on car c (the
 * cursor car, overlay s8 0x803B9FD0 + p, mirrored in u8 0x8013A075 for player
 * 1): 0x800B5FC4(); car slot S = 0x80153E88 + 8 p: +6 = 0xA0, +1 = c; game mode
 * 6 with s16 0x801164BE == 0: +2 = +3 = +4 = s8 0x80138664[s8 0x8012E67C[p]]
 * (team colour), else +2 / +3 / +4 = player rows of k5 / k6 / k7 at car c. When
 * every player has confirmed the screen requests state 0x40000 (0x803A1F90);
 * the caller does that. */
#include "ported/rt/pp_rt.h"

#define CDA(P, c, k) ((s32)pp_call_i(0x800CDA60u, "iii", "func_800CDA60", 3, pp_ai(P), pp_ai((u32)(c)), pp_ai((u32)(k))))
static s32 check(u32 fn, s32 pl, s32 v) { return (s32)pp_call_i(fn, "ii", "unlock_check", 2, pp_ai((u32)pl), pp_ai((u32)v)); }

/* SELECT TRACK: the venue as the screen leaves it. u8 0x8013A074 (the last
 * race track) is written in race mode (game mode 0) only: the emulator runs
 * through the screen with the D-pad (tools/gate/emu/capture_venue.py, docs/075
 * sec. 3) leave it untouched in STUNT (mode 4) and BATTLE (mode 6). */
void race_menu_track_select(s32 venue)
{
    if (pp_ld_s32(0x8014A110u) == 0) pp_st_u8(0x8013A074u, (u8)venue);
    pp_st_u8(0x801427A0u, (u8)venue);
    pp_st_u8(0x8014978Cu, (u8)venue);
}

/* car-select set-up 0x803A0FD8, the statements on main-image state up to the
 * per-player loop (0x803A0FD8..0x803A14A4), in ROM order. Left out (overlay
 * code / overlay data, die with the overlay; docs/075 sec. 6): 0x803A0498 (the
 * ghost-list screen helper, unported), the per-player cursor records and
 * 0x8039D300(p), the car-order lists, the overlay tables that keep the results
 * of 0x800A7D6C / 0x800B3B4C, the overlay camera floats.
 *   resource requests (0x80097798(id, 0, 0, 0, 0)): 0x3E; attract (s8
 *     0x80156994): 0x50, 0x3D; else venue (s8 0x8014978C) >= 6 ? 0x50 : 0x51;
 *   48 x 0x800A7D6C() (0x803A1288 loop, 0x803B9AA0..0x803B9B60);
 *   0x800C9BE0(); u8 0x80146180..83 = 0; f32 0x80154188 = 90.0; 0x800A5A40();
 *   s16 0x80151AD0 = s16 0x8014A108 (3 -> 4); game mode 2: 4, unless attract 2;
 *   0x800A6404(s16 0x80151AD0); 0x800BB140(1); 0x800B2928(1) (the team colour
 *   table 0x80138664 the confirm reads, the car-select car models); 0x800B8374();
 *   4 x 0x800B3B4C(-20, 0, -10, 10, 0xC0, 0, 0, 0). */
void race_menu_car_setup_begin(void)
{
    pp_call_i(0x80097798u, "iiiii", "resource_request", 5, pp_ai(0x3E), pp_ai(0), pp_ai(0), pp_ai(0), pp_ai(0));
    if (pp_ld_s8(0x80156994u) != 0) {
        pp_call_i(0x80097798u, "iiiii", "resource_request", 5, pp_ai(0x50), pp_ai(0), pp_ai(0), pp_ai(0), pp_ai(0));
        pp_call_i(0x80097798u, "iiiii", "resource_request", 5, pp_ai(0x3D), pp_ai(0), pp_ai(0), pp_ai(0), pp_ai(0));
    } else {
        u32 id = pp_ld_s8(0x8014978Cu) < 6 ? 0x51u : 0x50u;
        pp_call_i(0x80097798u, "iiiii", "resource_request", 5, pp_ai(id), pp_ai(0), pp_ai(0), pp_ai(0), pp_ai(0));
    }
    for (u32 a = 0x803B9AA0u; a != 0x803B9B60u; a += 4)
        pp_call_i(0x800A7D6Cu, "", "func_800A7D6C", 0);
    pp_call_v(0x800C9BE0u, "", "init_state_begin", 0);
    pp_st_u8(0x80146180u, 0); pp_st_u8(0x80146181u, 0); pp_st_u8(0x80146182u, 0); pp_st_u8(0x80146183u, 0);
    pp_st_f32(0x80154188u, 90.0f);
    pp_call_v(0x800A5A40u, "", "func_800A5A40", 0);
    pp_st_s16(0x80151AD0u, pp_ld_s16(0x8014A108u));
    if (pp_ld_s16(0x80151AD0u) == 3) pp_st_s16(0x80151AD0u, 4);
    if (pp_ld_s32(0x8014A110u) == 2) {
        pp_st_s16(0x80151AD0u, 4);
        if (pp_ld_s8(0x80156994u) == 0) pp_st_s16(0x80151AD0u, 2);
    }
    pp_call_i(0x800A6404u, "i", "car_render_full", 1, pp_ai((u32)(s32)pp_ld_s16(0x80151AD0u)));
    pp_call_v(0x800BB140u, "i", "audio_interrupt_handler", 1, pp_ai(1));
    pp_call_v(0x800B2928u, "i", "sfx_position_3d", 1, pp_ai(1));
    pp_call_v(0x800B8374u, "", "particle_lifetime_set", 0);
    for (int k = 0; k < 4; k++)
        pp_call_i(0x800B3B4Cu, "iiiiiiii", "ambient_sound_set", 8, pp_ai((u32)-20), pp_ai(0), pp_ai((u32)-10), pp_ai(10),
                  pp_ai(0xC0), pp_ai(0), pp_ai(0), pp_ai(0));
}

/* the car-select frame after every player confirmed: 0x800D7E88(0)
 * (0x803A3A1C; registry label "drone_target_update"): per human player the
 * control mapping (player record +0x18..+0x3C, button masks from the table
 * 0x801118E4 by the profile's control set-up). The next frame runs 0x803A0498
 * (overlay, unported) and requests 0x40000 (the caller). */
void race_menu_car_select_end(void)
{
    pp_call_v(0x800D7E88u, "i", "drone_target_update", 1, pp_ai(0));
}

/* car-select set-up, player p (0x803A17B4..0x803A1ACC) */
void race_menu_car_setup(s32 p)
{
    u32 rec = 0x8014A118u + 0x4Cu * (u32)p;
    u32 row = 13u * (u32)(p + 1), frow = 52u * (u32)(p + 1);
    static const u32 tab[10] = { 0x8011103Cu, 0x80111080u, 0x8011119Cu, 0x80111230u, 0x8011128Cu,
                                 0x80111604u, 0x80111648u, 0x8011168Cu, 0x8011157Cu, 0x801115C0u };
    static const u32 chk[4] = { 0, 0x800F7604u, 0x800F75D0u, 0x800F75B0u };
    for (s32 c = 0; c < 13; c++) {
        pp_st_u8(tab[0] + row + (u32)c, (u8)CDA(pp_ld_u32(rec + 0x48), c, 0));
        for (s32 k = 1; k <= 3; k++) {
            u32 a = tab[k] + row + (u32)c;
            pp_st_u8(a, (u8)CDA(pp_ld_u32(rec + 0x48), c, k));
            if (!check(chk[k], p, pp_ld_s8(a))) {
                for (;;) {
                    pp_st_u8(a, (u8)(pp_ld_s8(a) - 1));
                    if (pp_ld_s8(a) < 0) { pp_st_u8(a, 0); break; }
                    if (check(chk[k], p, pp_ld_s8(a))) break;
                }
            }
            pp_call_v(0x800C7578u, "iiii", "func_800C7578", 4, pp_ai(pp_ld_u32(rec + 0x48)), pp_ai((u32)c), pp_ai((u32)k),
                      pp_ai((u32)(s32)pp_ld_s8(a)));
        }
        {
            u32 a = tab[4] + row + (u32)c;
            pp_st_u8(a, (u8)CDA(pp_ld_u32(rec + 0x48), c, 4));
            if (pp_ld_s32(0x8014A110u) != 4 && pp_ld_s8(a) >= 2) pp_st_u8(a, 1);
        }
        for (s32 k = 5; k <= 9; k++) pp_st_u8(tab[k] + row + (u32)c, (u8)CDA(pp_ld_u32(rec + 0x48), c, k));
        s32 v10 = CDA(pp_ld_u32(rec + 0x48), c, 10);
        pp_st_f32(0x801112DCu + frow + 4u * (u32)c, (f32)v10 / 100.0f + 0.75f);
        s32 v11 = CDA(pp_ld_u32(rec + 0x48), c, 11);
        pp_st_f32(0x801113E0u + frow + 4u * (u32)c, (f32)v11 / 100.0f + 0.75f);
        if (pp_ld_s8(0x801407D0u) == 0) {
            pp_st_f32(0x801112DCu + frow + 4u * (u32)c, pp_ld_f32(0x801112DCu + 4u * (u32)c));
            pp_st_f32(0x801113E0u + frow + 4u * (u32)c, pp_ld_f32(0x801113E0u + 4u * (u32)c));
        }
    }
    /* 0x803A1CAC..0x803A1D50 (the same per-player loop, after the overlay's cursor /
     * car-order statements): u8 rec+0x42 = 6 in game mode 6, else 0x800CDDE8(P) and,
     * while 0x800F75EC(p, v) == 0, v -= 2 (u8); then the player's row of the 13-byte
     * table 0x80110E78 (row p + 1, all 13 cars) = rec+0x42. (Found by the emulator
     * comparison, docs/075 sec. 4: BATTLE rows 0x80110E85.. = 6.) */
    if (pp_ld_s32(0x8014A110u) == 6) pp_st_u8(rec + 0x42, 6);
    else {
        pp_st_u8(rec + 0x42, (u8)pp_call_i(0x800CDDE8u, "i", "func_800CDDE8", 1, pp_ai(pp_ld_u32(rec + 0x48))));
        while ((s32)pp_call_i(0x800F75ECu, "ii", "unlock_check", 2, pp_ai((u32)p), pp_ai((u32)pp_ld_u8(rec + 0x42))) == 0)
            pp_st_u8(rec + 0x42, (u8)(pp_ld_u8(rec + 0x42) - 2));
    }
    for (s32 c = 0; c < 13; c++) pp_st_u8(0x80110E78u + row + (u32)c, pp_ld_u8(rec + 0x42));
}

/* car-select confirm, player p on car c (0x803A24F0..0x803A25F0) */
void race_menu_car_confirm(s32 p, s32 c)
{
    /* a0 = the player's pressed-button word, which holds the A press (game encoding
     * A = 3: the confirm's test is a0 & 3) -> sound 0x2E */
    pp_call_v(0x800B5FC4u, "i", "resource_type_select", 1, pp_ai(3));
    u32 s = 0x80153E88u + 8u * (u32)p;
    pp_st_u8(s + 6, 0xA0);
    pp_st_u8(s + 1, (u8)c);
    u32 row = 13u * (u32)(p + 1) + (u32)c;
    if (pp_ld_s32(0x8014A110u) == 6 && pp_ld_s16(0x801164BEu) == 0) {
        s8 v = pp_ld_s8(0x80138664u + (u32)(s32)pp_ld_s8(0x8012E67Cu + (u32)p));
        pp_st_u8(s + 2, (u8)v); pp_st_u8(s + 3, (u8)v); pp_st_u8(s + 4, (u8)v);
    } else {
        pp_st_u8(s + 2, (u8)pp_ld_s8(0x80111604u + row));
        pp_st_u8(s + 3, (u8)pp_ld_s8(0x80111648u + row));
        pp_st_u8(s + 4, (u8)pp_ld_s8(0x8011168Cu + row));
    }
    if (p == 0) pp_st_u8(0x8013A075u, (u8)c);
}

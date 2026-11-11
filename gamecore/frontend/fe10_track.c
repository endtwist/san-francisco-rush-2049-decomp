/* gamecore/frontend/fe10_track.c — front-end overlay (image A) functions of the
 * SELECT TRACK screen (front-end state 0x80), hand-ported 1:1 from the ROM
 * disassembly (tools/playable/mdis.py ADDR fn --dump
 * gamecore/frontend/fixtures/track.bin.gz), lane fe10 (docs/076). Every ROM
 * store and call is kept, in ROM order; every value is read from the mirror
 * (no ROM data compiled in). Registered for image A (origin 'A') by
 * gamecore/ported/hand/fe10_adapters.c; boot_overlay_install() routes it.
 *
 * Data (overlay .data/.bss, read from the mirror):
 *   0x803B6B14..0x803B7714  48 0x40-byte screen records, +4 sound handle (-1 none)
 *   0x803B7714  s32 (cleared on exit)      0x803B7718 s32 "venue changed" flag
 *   0x803B7738  s32 string ids of the six rows + the heading (index 0x13)
 *   0x803B7CD0  sound handle               0x803B7CD4 s8 screen set up (0 -> 0x8038DFEC)
 *   0x803B7CE0  f32 (1.0 - x toggled by option row 12)
 *   0x803B7CE4..0x803B8284  20 0x48-byte venue records, +0 sound handle
 *   0x803B8284  sound handle
 *   0x803BA84E  s16 venue shown            0x803BA852 s16 count for 0x803BA856
 *   0x803BA856  s16 (row-0 secondary index) 0x803BA85A s16 cursor row
 *   0x803BA878  s16 first visible row      0x803BA898 s16 row count
 *   0x803BA8B0  s16 row kind [row] (0..20 options, 0x14 ...)
 *   0x803BA908  s8                          0x803BA910 s8
 *   0x803BAAE0  s8 venue models loaded      0x803BAAE8 / 0x803BAB58 / 0x803BABC8 / 0x803BABE8 per row 0..6
 *   0x803BAC90  s32 venue (copy)
 * Globals: 0x801174B4 game state, 0x801174BC state at entry, 0x8015694C pad-1
 * edge word (A/B 3, START 4), 0x80156944 held word, 0x80149784 repeat word
 * (left 0x1000, right 0x2000, up 0x400, down 0x800), 0x8014978C s8 venue,
 * 0x80156994 s8 attract, 0x8014A108 s16 players, 0x8014A110 s32 game mode,
 * 0x8014A118 + 0x4C p player records (+0x48 profile), 0x80146108 race options
 * (+0x15..+0x28), 0x8014611D 20 option bytes (indices 0x15..0x28),
 * 0x80157244 s8 link flag, 0x8013F1D9 s8, 0x80154628 s8, 0x801543D4 u8,
 * 0x8002EB70 s16 gfx tasks in flight, 0x80140BDC u8 language.
 *
 * fe10-mutate targets: track,track_leave ; funcs: gfx_wait,fe_track_leave,options_to_profile,step_lohi,step_pos,toggle,flip,stack_residue,fe_track_screen */
#include "ported/rt/pp_rt.h"

#define CI(addr, sig, lbl, n, ...) pp_call_i(addr, sig, lbl, n, ##__VA_ARGS__)
#define CV(addr, sig, lbl, n, ...) pp_call_v(addr, sig, lbl, n, ##__VA_ARGS__)
#define A pp_ai

/* the gfx-task busy-wait (lh 0x8002EB70 / bnel spin): interrupts run on the
 * N64; the host hands hardware time on through the same hook the race load
 * uses (gamecore/race/race_load.c; set by the boot runner / app) */
extern void (*race_load_spin_hook)(void);
static void gfx_wait(void)
{
    while (pp_ld_s16(0x8002EB70u) != 0) {
        if (!race_load_spin_hook) pp_fault("fe10: gfx task count != 0 and no host spin hook", 0x8038BA1Cu);
        race_load_spin_hook();
    }
}

#define REC0   0x8014A118u
#define VENUE  0x8014978Cu
#define ATTR   0x80156994u
#define OPT    0x80146108u
#define CURSOR 0x803BA85Au
#define KIND(r) (0x803BA8B0u + 2u * (u32)(s32)(r))

/* 0x8038B940 (leave SELECT TRACK; frame 0x18, clobbers s0..s7 / fp without
 * saving them: every caller reloads its s-registers after the call):
 * the 48 screen records' sounds (+4 != -1: 0x80090254 ((s16)h) while the game
 * state has a bit of 0x7C03FFFE; +4 = -1), 0x803B7714 = 0, the screen sound
 * 0x803B7CD0 (0x800B358C, = 0), 0x800B557C, 0x8038AE50, the sound 0x803B8284;
 * wait for the gfx tasks; if the venue models are loaded (0x803BAAE0): the 20
 * venue records' sounds, wait again, the six rows + heading (string id
 * 0x803B7738[k < 6 ? k : 0x13] -> 0x80092E2C (id, 0, language - 1, 1) -> the
 * string's 0x58-byte glyph record (table 0x801161F4 [v >> 10] + (v & 0x3FF) *
 * 0x58) +0x18..+0x24 = the row's 16 bytes 0x803BAB58 + 16 k), release the two
 * objects 0x803BABC8 / 0x803BABE8 + 4 k (0x800960D4), clear them and
 * 0x803BAAE8 + 16 k + 8 / + 12; 0x803BAAE0 = 0; then 0x800A5B3C, 0x803B7CD4 = 0. */
void fe_track_leave(void)
{
    PP_FRAME_ROM(fp, 0x18); (void)fp;
    for (u32 r = 0x803B6B14u; r != 0x803B7714u; r += 0x40) {
        s32 h = pp_ld_s32(r + 4);
        if (h == -1) continue;
        if (pp_ld_u32(0x801174B4u) & 0x7C03FFFEu)
            CV(0x80090254u, "i", "sound_call_minimal", 1, A((u32)(s32)(s16)h));
        pp_st_u32(r + 4, 0xFFFFFFFFu);
    }
    pp_st_u32(0x803B7714u, 0);
    if (pp_ld_u32(0x803B7CD0u) != 0) {
        CV(0x800B358Cu, "i", "sound_stop", 1, A(pp_ld_u32(0x803B7CD0u)));
        pp_st_u32(0x803B7CD0u, 0);
    }
    CV(0x800B557Cu, "", "ambient_sounds_clear", 0);
    CV(0x8038AE50u, "", "fe_track_8038AE50", 0);
    {
        s32 h = pp_ld_s32(0x803B8284u);
        if (h != -1) {
            CV(0x80090254u, "i", "sound_call_minimal", 1, A((u32)(s32)(s16)h));
            pp_st_u32(0x803B8284u, 0xFFFFFFFFu);
        }
    }
    gfx_wait();
    if (pp_ld_s8(0x803BAAE0u) != 0) {
        for (u32 r = 0x803B7CE4u; r != 0x803B8284u; r += 0x48) {
            s32 h = pp_ld_s32(r);
            if (h == -1) continue;
            CV(0x80090254u, "i", "sound_call_minimal", 1, A((u32)(s32)(s16)h));
            pp_st_u32(r, 0xFFFFFFFFu);
        }
        gfx_wait();
        for (s32 k = 0; k != 7; k++) {
            s32 idx = k < 6 ? k : 0x13;
            s32 lang = (s32)(s8)(pp_ld_u8(0x80140BDCu) - 1);
            s32 v = (s32)CI(0x80092E2Cu, "iiii", "string_copy_format", 4,
                            A(pp_ld_u32(0x803B7738u + 4u * (u32)idx)), A(0), A((u32)lang), A(1));
            u32 g = pp_ld_u32(0x801161F4u + ((u32)(v >> 10) << 3)) + ((u32)v & 0x3FFu) * 0x58u;
            u32 src = 0x803BAB58u + 16u * (u32)k;
            pp_st_u32(g + 0x18, pp_ld_u32(src));
            pp_st_u32(g + 0x1C, pp_ld_u32(src + 4));
            pp_st_u32(g + 0x20, pp_ld_u32(src + 8));
            pp_st_u32(g + 0x24, pp_ld_u32(src + 12));
            u32 o1 = 0x803BABC8u + 4u * (u32)k, o2 = 0x803BABE8u + 4u * (u32)k;
            if (pp_ld_u32(o1) != 0) CV(0x800960D4u, "i", "audio_effect_process", 1, A(pp_ld_u32(o1)));
            u32 b = pp_ld_u32(o2);
            pp_st_u32(o1, 0);
            if (b != 0) CV(0x800960D4u, "i", "audio_effect_process", 1, A(b));
            pp_st_u32(o2, 0);
            pp_st_u32(0x803BAAE8u + 16u * (u32)k + 8, 0);
            pp_st_u32(0x803BAAE8u + 16u * (u32)k + 12, 0);
        }
        pp_st_u8(0x803BAAE0u, 0);
    }
    CV(0x800A5B3Cu, "", "func_800A5B3C", 0);
    pp_st_u8(0x803B7CD4u, 0);
}
static void leave(void) { CV(0x8038B940u, "", "fe_track_leave", 0); }

/* the 20 option bytes 0x8014611D.. (indices 0x15..0x28) of player record r
 * into its profile: 0x800B4818 (profile, index, value) */
static void options_to_profile(u32 rec)
{
    u32 s0 = 0x8014611Du;
    for (u32 k = 0x15; k != 0x29; k++, s0++)
        CV(0x800B4818u, "iii", "audio_bus_mix", 3, A(pp_ld_u32(rec + 0x48)), A(k & 0xFF), A((u32)(s32)pp_ld_s8(s0)));
}

/* one option row: byte b (race options + off) stepped by d, wrapped low / high */
static void step_lohi(u32 off, s32 d, s32 lo_v, s32 hi_lim, s32 hi_v)
{
    /* v < 0 -> lo_v; v >= hi_lim -> hi_v */
    pp_st_u8(OPT + off, (u8)(pp_ld_s8(OPT + off) + d));
    s32 v = pp_ld_s8(OPT + off);
    if (v < 0) pp_st_u8(OPT + off, (u8)lo_v);
    else if (v >= hi_lim) pp_st_u8(OPT + off, (u8)hi_v);
}
static void step_pos(u32 off, s32 d, s32 lo_v, s32 hi_lim, s32 hi_v)
{
    /* v <= 0 -> lo_v; v >= hi_lim -> hi_v */
    pp_st_u8(OPT + off, (u8)(pp_ld_s8(OPT + off) + d));
    s32 v = pp_ld_s8(OPT + off);
    if (v <= 0) pp_st_u8(OPT + off, (u8)lo_v);
    else if (v >= hi_lim) pp_st_u8(OPT + off, (u8)hi_v);
}
static void toggle(u32 off) { pp_st_u8(OPT + off, pp_ld_s8(OPT + off) == 0 ? 1 : 0); }
static void flip(u32 off) { pp_st_u8(OPT + off, (u8)(pp_ld_s8(OPT + off) ^ 1)); }

/* Stack residue (an uninitialised read the ROM depends on). 0x80092360
 * (frame 0x28) saves the caller's s0 at its sp + 0x14 = this function's sp -
 * 0x14. 0x8038A820 (frame 0x60), called later in the same frame at the same
 * sp, builds a row colour in the word at its sp + 0x4C = the same slot and
 * writes only bytes 0..2 of it on most rows: the colour's last byte (alpha) is
 * the low byte of this function's s0 at the sound call. In the ROM s0 holds
 * the end pointer of the player-record loop (0x8014A118 + 0x4C x players); a C
 * port has no s0, so the slot is written here with that value (oracle: the
 * up / down cases differ in exactly that byte without it). */
static void stack_residue(u32 fp, u32 s0) { pp_st_u32(fp - 0x14, s0); }

/* 0x8038E5DC (SELECT TRACK, state 0x80).
 * Entry: a state change while the screen runs (0x801174BC != 1 and != the
 * current state) requests 0x100 and returns; else 0x801174BC = 1. Set-up
 * 0x8038DFEC while 0x803B7CD4 == 0; per-frame 0x8038C5EC. A player whose
 * profile's car record is gone (0x800A361C) -> leave, state 0x20. Link flag
 * 0x80157244 -> leave, state 4.
 * Edge word & 3 (A / B; not on OBSTACLE 1 (venue 5) unless attract):
 * 0x800B5FC4 (edge word), request 0x100 (car select), leave, every player's
 * 20 option bytes into the profile (0x800B4818). & 4 (START): sound 0x26
 * (0x80092360), leave, back to 0x4000 (CIRCUIT, game mode 3) or 0x40.
 * Held & 0x3080 (left / right): d = -1 (repeat & 0x1000) / 1 (& 0x2000) / 0;
 * on rows that do not take it (CIRCUIT: 0x80154628 > 0 or row kind != 0x14;
 * d = 0 and 0x803BA910 == 0; mode 2 on a kind-2 row) nothing; else 0x800B5F88,
 * d negated when s8 0x8013F1D9 >= 2, and the row kind (0..20) steps its
 * option (row 0: the venue, skipping those 0x8038B834 rejects, then the 20
 * option bytes from the profile (0x800B4B94) and 0x803B7718 = 1 unless
 * attract; rows 1..20: race options 0x80146108 + 0x15..0x28, d = 0 restores
 * the default), then 0x800C9BE0 and player 1's 20 option bytes into the
 * profile. Else up / down (repeat 0x400 / 0x800; not on OBSTACLE 1 unless
 * attract): sound 0x28 / 0x27, cursor -1 / +1 wrapping over the row count
 * 0x803BA898. Then the visible window 0x803BA878 follows the cursor
 * (cursor - 1 .. cursor - 2, at most count - 4, at least 0); 0x803BA908 =
 * (CIRCUIT and 0x80154628 == 0 and the row kind is 0x14). When the venue
 * changed (s16 0x803BA84E): 0x803BAC90 / 0x803BA84E = venue, and each player's
 * profile records it (0x800CDAE0 (profile, game mode, index): modes 0..2
 * tracks 0..5, mode 4 stunt arenas 14..17 -> 0..3, mode 6 battle arenas
 * 6..13 -> 0..7; jump table 0x803B93A8). Then 0x8038B3EC, 0x8038A820,
 * 0x8038A634 (0), 0x800B821C (1), 0x800B811C. */
void fe_track_screen(void)
{
    PP_FRAME_ROM(fp, 0x78);
    u32 st0 = pp_ld_u32(0x801174BCu);
    if (st0 != 1) {
        if (pp_ld_u32(0x801174B4u) != st0) { CV(0x800B5570u, "i", "func_800B5570", 1, A(0x100)); return; }
        pp_st_u32(0x801174BCu, 1);
    }
    if (pp_ld_s8(0x803B7CD4u) == 0) CV(0x8038DFECu, "", "fe_track_setup", 0);
    CV(0x8038C5ECu, "", "fe_track_frame", 0);
    u32 s0 = REC0;   /* the ROM's s0 after this loop: see stack_residue() */
    for (s32 p = 0; p < pp_ld_s16(0x8014A108u); p++, s0 += 0x4C) {
        u32 rec = REC0 + 0x4Cu * (u32)p;
        u32 v = pp_ld_u32(pp_ld_u32(pp_ld_u32(rec + 0x48)) + 8);
        if (v == 0) continue;
        if (CI(0x800A361Cu, "i", "func_800A361C", 1, A(pp_ld_u8(pp_ld_u32(v) + 0x10))) != 0) {
            leave();
            CV(0x800B5570u, "i", "func_800B5570", 1, A(0x20));
            return;
        }
    }
    if (pp_ld_s8(0x80157244u) != 0) {
        leave();
        CV(0x800B5570u, "i", "func_800B5570", 1, A(4));
        return;
    }
    u32 edge = pp_ld_u32(0x8015694Cu);
    if ((edge & 3) && (pp_ld_s8(ATTR) != 0 || pp_ld_s8(VENUE) != 5)) {
        CV(0x800B5FC4u, "i", "resource_type_select", 1, A(edge));
        CV(0x800B5570u, "i", "func_800B5570", 1, A(0x100));
        leave();
        pp_st_u32(fp + 0x70, 0);
        if (pp_ld_s16(0x8014A108u) <= 0) return;
        u32 rec = REC0;
        do {
            options_to_profile(rec);
            pp_st_u32(fp + 0x70, pp_ld_u32(fp + 0x70) + 1);
            rec += 0x4C;
        } while ((s32)pp_ld_u32(fp + 0x70) < pp_ld_s16(0x8014A108u));
        return;
    }
    if (edge & 4) {
        CI(0x80092360u, "iiii", "entity_flags_apply", 4, A(0x26), A(0), A(1), A(0));
        leave();
        CV(0x800B5570u, "i", "func_800B5570", 1, A(pp_ld_s32(0x8014A110u) == 3 ? 0x4000 : 0x40));
        return;
    }
    s32 a1;
    if (pp_ld_u32(0x80156944u) & 0x3080u) {
        u32 rep = pp_ld_u32(0x80149784u);
        s32 d = (rep & 0x1000) ? -1 : (rep & 0x2000) ? 1 : 0;
        a1 = pp_ld_s32(0x8014A110u);
        int skip;
        if (a1 == 3 && (pp_ld_s8(0x80154628u) > 0 || pp_ld_s16(KIND(pp_ld_s16(CURSOR))) != 0x14)) skip = 1;
        else if (d == 0 && pp_ld_s8(0x803BA910u) == 0) skip = 1;
        else skip = a1 == 2 && pp_ld_s16(KIND(pp_ld_s16(CURSOR))) == 2;
        if (skip) goto venue_check;
        CV(0x800B5F88u, "i", "audio_doppler", 1, A(rep));
        if (pp_ld_s8(0x8013F1D9u) >= 2) d = -d;
        u32 kind = pp_ld_u16(KIND(pp_ld_s16(CURSOR)));
        switch (kind < 21 ? kind : 21) {
        case 0:
            if (d == 0) break;
            pp_st_s16(0x803BA856u, (s16)(pp_ld_s16(0x803BA856u) + d));
            if (pp_ld_s16(0x803BA856u) < 0) pp_st_s16(0x803BA856u, (s16)(pp_ld_s16(0x803BA852u) - 1));
            else if (pp_ld_s16(0x803BA856u) >= pp_ld_s16(0x803BA852u)) pp_st_s16(0x803BA856u, 0);
            do {
                pp_st_u8(VENUE, (u8)(pp_ld_s8(VENUE) + d));
                if (pp_ld_s8(VENUE) < 0) pp_st_u8(VENUE, 0x12);
                else if (pp_ld_s8(VENUE) >= 0x13) pp_st_u8(VENUE, 0);
            } while (CI(0x8038B834u, "i", "fe_track_venue_ok", 1, A((u32)(s32)pp_ld_s8(VENUE))) == 0);
            {
                u32 s0 = 0x8014611Du;
                for (u32 k = 0x15; k != 0x29; k++, s0++)
                    pp_st_u8(s0, (u8)CI(0x800B4B94u, "ii", "reverb_setup", 2, A(pp_ld_u32(REC0 + 0x48)), A(k & 0xFF)));
            }
            if (pp_ld_s8(ATTR) == 0) pp_st_u32(0x803B7718u, 1);
            break;
        case 1:  if (d) step_lohi(0x19, d, 1, 2, 0); else pp_st_u8(OPT + 0x19, 0); break;
        case 2:  if (d) step_pos(0x15, d, 8, 9, 1); else pp_st_u8(OPT + 0x15, 3); break;
        case 3:  if (d) step_lohi(0x20, d, 2, 3, 0); else pp_st_u8(OPT + 0x20, 0); break;
        case 4:  if (d) toggle(0x21); else pp_st_u8(OPT + 0x21, 0); break;
        case 5:  if (d) step_pos(0x22, d, 100, 101, 1); else pp_st_u8(OPT + 0x22, 0x45); break;
        case 6:  if (d) step_pos(0x23, d, 20, 21, 1); else pp_st_u8(OPT + 0x23, 5); break;
        case 7:  if (d) step_pos(0x24, d, 50, 51, 1); else pp_st_u8(OPT + 0x24, 30); break;
        case 8:  if (d) toggle(0x25); else pp_st_u8(OPT + 0x25, 0); break;
        case 9:
            if (d) {
                pp_st_u8(OPT + 0x26, (u8)(pp_ld_s8(OPT + 0x26) + d * 5));
                s32 v = pp_ld_s8(OPT + 0x26);
                if (v < 5) pp_st_u8(OPT + 0x26, 50);
                else if (v >= 51) pp_st_u8(OPT + 0x26, 5);
            } else pp_st_u8(OPT + 0x26, 10);
            break;
        case 10: if (d) step_pos(0x27, d, 20, 21, 1); else pp_st_u8(OPT + 0x27, 8); break;
        case 11: if (d) flip(0x28); else pp_st_u8(OPT + 0x28, 0); break;
        case 12:
            if (d) flip(0x1B); else pp_st_u8(OPT + 0x1B, 0);
            CV(0x8038B388u, "", "fe_track_8038B388", 0);
            CV(0x8038AEB0u, "", "fe_track_8038AEB0", 0);
            pp_st_f32(0x803B7CE0u, 1.0f - pp_ld_f32(0x803B7CE0u));
            break;
        case 13:
            if (d) {
                if ((pp_ld_u32(REC0 + 8) & 0x3C000u) == 0x3C000u) pp_st_u8(OPT + 0x1C, 2);
                else toggle(0x1C);
            } else pp_st_u8(OPT + 0x1C, 0);
            CV(0x8038B388u, "", "fe_track_8038B388", 0);
            CV(0x8038AEB0u, "", "fe_track_8038AEB0", 0);
            break;
        case 14: if (d) step_lohi(0x1D, d, 3, 4, 0); else pp_st_u8(OPT + 0x1D, 0); break;
        case 15: if (d) step_lohi(0x1E, d, 4, 5, 0); else pp_st_u8(OPT + 0x1E, 0); break;
        case 16: if (d) step_lohi(0x17, d, 3, 4, 0); else pp_st_u8(OPT + 0x17, 1); break;
        case 17:
            if (d) {
                pp_st_u8(OPT + 0x16, (u8)(pp_ld_s8(OPT + 0x16) + d));
                s32 v = pp_ld_s8(OPT + 0x16);
                if (v >= 6) pp_st_u8(OPT + 0x16, 0);
                else if (v < 0) pp_st_u8(OPT + 0x16, 5);
            } else pp_st_u8(OPT + 0x16, 5);
            break;
        case 18: if (d) step_lohi(0x18, d, 5, 6, 0); else pp_st_u8(OPT + 0x18, 2); break;
        case 19: if (d) step_lohi(0x1A, d, 2, 3, 0); else pp_st_u8(OPT + 0x1A, 2); break;
        case 20:
            if (d) flip(0x1F); else pp_st_u8(OPT + 0x1F, 0);
            if (pp_ld_s32(0x8014A110u) == 3) {
                u32 rec = REC0 + 0x4Cu * pp_ld_u8(0x801543D4u);
                u32 o = pp_ld_u32(pp_ld_u32(pp_ld_u32(pp_ld_u32(rec + 0x48)) + 0x2C));
                pp_st_u8(o + 0x6F9, (u8)pp_ld_s8(OPT + 0x1F));
            }
            break;
        default: break;
        }
        CV(0x800C9BE0u, "", "init_state_begin", 0);
        options_to_profile(REC0);
    } else {
        u32 rep = pp_ld_u32(0x80149784u);
        if (rep & 0x400) {
            if (pp_ld_s8(ATTR) != 0 || pp_ld_s8(VENUE) != 5) {
                CI(0x80092360u, "iiii", "entity_flags_apply", 4, A(0x28), A(0), A(1), A(0));
                stack_residue(fp, s0);
                pp_st_s16(CURSOR, (s16)(pp_ld_s16(CURSOR) - 1));
                if (pp_ld_s16(CURSOR) < 0) pp_st_s16(CURSOR, (s16)(pp_ld_s16(0x803BA898u) - 1));
            }
        } else if (rep & 0x800) {
            if (pp_ld_s8(ATTR) != 0 || pp_ld_s8(VENUE) != 5) {
                CI(0x80092360u, "iiii", "entity_flags_apply", 4, A(0x27), A(0), A(1), A(0));
                stack_residue(fp, s0);
                pp_st_s16(CURSOR, (s16)(pp_ld_s16(CURSOR) + 1));
                if (pp_ld_s16(CURSOR) >= pp_ld_s16(0x803BA898u)) pp_st_s16(CURSOR, 0);
            }
        }
    }
    {
        s32 cur = pp_ld_s16(CURSOR), cnt = pp_ld_s16(0x803BA898u);
        s32 top = pp_ld_s16(0x803BA878u);
        if (cur - 1 < top) { pp_st_s16(0x803BA878u, (s16)(cur - 1)); top = pp_ld_s16(0x803BA878u); }
        if (top < cur - 2) { pp_st_s16(0x803BA878u, (s16)(cur - 2)); top = pp_ld_s16(0x803BA878u); }
        if (cnt - 4 < top) { pp_st_s16(0x803BA878u, (s16)(cnt - 4)); top = pp_ld_s16(0x803BA878u); }
        if (top < 0) pp_st_s16(0x803BA878u, 0);
    }
    a1 = pp_ld_s32(0x8014A110u);
venue_check:;
    {
        s32 venue = pp_ld_s8(VENUE);
        u32 f = a1 != 3;
        if (!f) {
            f = pp_ld_s8(0x80154628u) == 0;
            if (f) f = pp_ld_s16(KIND(pp_ld_s16(CURSOR))) == 0x14;
        }
        pp_st_u8(0x803BA908u, (u8)f);
        if (pp_ld_s16(0x803BA84Eu) != venue) {
            pp_st_u32(0x803BAC90u, (u32)venue);
            pp_st_s16(0x803BA84Eu, (s16)venue);
            for (s32 p = 0; p < pp_ld_s16(0x8014A108u); p++) {
                u32 mode = pp_ld_u32(0x8014A110u);
                s32 v = pp_ld_s8(VENUE), lo, hi;
                if (mode >= 7) continue;
                switch (mode) {   /* jump table 0x803B93A8 */
                case 0: case 1: case 2: lo = 0; hi = 6; break;
                case 4: lo = 14; hi = 18; break;
                case 6: lo = 6; hi = 14; break;
                default: continue;
                }
                if (v < lo || v >= hi) continue;
                CV(0x800CDAE0u, "iii", "menu_text_input", 3, A(pp_ld_u32(REC0 + 0x4Cu * (u32)p + 0x48)), A(mode), A((u32)(v - lo) & 0xFF));
            }
        }
    }
    CV(0x8038B3ECu, "", "fe_track_8038B3EC", 0);
    CV(0x8038A820u, "", "fe_track_8038A820", 0);
    CV(0x8038A634u, "i", "fe_track_8038A634", 1, A(0));
    CV(0x800B821Cu, "i", "particle_position_set", 1, A(1));
    CV(0x800B811Cu, "", "Effects_UpdateEmitters", 0);
}

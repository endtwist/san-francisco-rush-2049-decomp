/* gamecore/frontend/fe10_cheats.c — front-end overlay (image A): the CHEATS
 * screen handler 0x8039C910 (front-end state 0x08000000; frame 0x20, saves
 * only ra), hand-ported 1:1 from the ROM disassembly (tools/playable/mdis.py
 * 0x8039C910 fn --dump dumps/load10/emu/menu.bin.gz), lane fe10 (docs/076).
 * Reached from the main menu with the CHEATS-menu code. Every ROM store and
 * call is kept, in ROM order; every value is read from the mirror (no ROM data
 * compiled in). Its UI draw callback 0x803A5358 is a separate function (not
 * here). Registered for image A (origin 'A') by
 * gamecore/ported/hand/fe10_adapters.c; boot_overlay_install() routes it.
 *
 * Behaviour (ROM order):
 *   Set-up (s8 0x803B308C == 0): the 21 shown item values (s16 table
 *   0x801164A4 [k]) from the game's cheat bytes: [0] s8 0x8017A4D8, [1]
 *   0x8013FECC, [2] 0x8013FECD, [4] 0x801403D0, [5] 0x801427A1, [6] 0x80142B00,
 *   [7] 0x80140418, [8] 0x8014061A, [9] 0x8013F2FC, [10] (s8 0x80142DB0 == 2),
 *   [11] 0x80143F1C, [12] 0x8017A634, [17] 0x801407B0, [18] 0x801613AB, [20]
 *   0x801427A0 (>= 9 -> 0, < 0 -> 8), [19] 0x801407D0 ([3], [13..16] are kept
 *   in the table itself); 0x800B8374 (); 0x800B37E8 (0, 0, 0x803B3068, 1) ->
 *   the screen sound 0x803B3090; cursor s32 0x803B3094 = 0, exit request s32
 *   0x803B3098 = 0; the code matcher's record 0x803B4278 = 0x803B3460 + 0xA4 x
 *   cursor (0xA4-byte code records: +0 u8 count, +4 held words, +0x54 pressed
 *   words), its f32 timer 0x803B427C = 0, its step 0x803B4280 = 0; set up = 1.
 *   Pad-1 edge word s32 0x8015694C: A|START (& 5): 0x80092360 (A ? 0x2E :
 *   0x26, 0, 1, 0), exit request = 2. Else the repeat word 0x80149784 & 0xC00:
 *   0x400 -> 0x80092360 (0x28, 0, 1, 0), cursor - 1 (< 0 -> 20); 0x800 ->
 *   0x80092360 (0x27, 0, 1, 0), cursor + 1 (> 20 -> 0); the matcher record
 *   for the new cursor, timer 0, step 0.
 *   Edge & 0x3000 (left 0x1000 d = -1 / right 0x2000 d = +1, d kept in the
 *   frame at sp + 0x1C) on an unlocked item (s8 0x8011648C [cursor] != 0):
 *   0x800B5F88 (edge); cursor < 21 (unsigned, jump table 0x803B95BC): items
 *   0..2, 4..9, 17, 19 flip their byte (^ 1) and copy it into the table; 3,
 *   13..16 flip the table entry; 10: byte 0 -> 2, else 0, table = (byte == 2);
 *   11 / 12 / 18: byte + d wrapped to 0..2 / 0..2 / 0..3; 20: byte 0x801427A0
 *   (>= 0x13 -> - 0x12, else 0) + d wrapped to 0..8, table = it, non-zero ->
 *   + 0x12.
 *   Item at the cursor still locked: 0x8038F648 () (the code matcher: 1 = the
 *   record's code completed) -> 0x8011648C [cursor].
 *   Link flag s8 0x80157244 != 0, else exit request != 0: the screen sound
 *   (0x800B358C, = 0), 0x800B557C (), set up = 0, 0x800B5570 (4 / 0x10).
 *
 * fe10-mutate targets: cheats ; funcs: flip,step,leave,fe_cheats_screen */
#include "ported/rt/pp_rt.h"
#include <string.h>

#define CI(addr, sig, lbl, n, ...) pp_call_i(addr, sig, lbl, n, ##__VA_ARGS__)
#define CV(addr, sig, lbl, n, ...) pp_call_v(addr, sig, lbl, n, ##__VA_ARGS__)
#define A pp_ai

#define VAL(k)   (0x801164A4u + 2u * (u32)(k))    /* s16 shown item values */
#define FLAG     0x8011648Cu                      /* s8 per-item unlocked */
#define SETUP    0x803B308Cu
#define SND      0x803B3090u
#define CURSOR   0x803B3094u
#define EXITREQ  0x803B3098u
#define CODEREC  0x803B4278u
#define PAD      0x8015694Cu

/* lb b; b ^ 1 -> sb; lb; sh into the table entry k */
static void flip(u32 b, u32 k)
{
    pp_st_u8(b, (u8)(pp_ld_s8(b) ^ 1));
    pp_st_s16(VAL(k), pp_ld_s8(b));
}

/* byte b + d, wrapped: >= n -> 0, < 0 -> n - 1; the result into entry k */
static void step(u32 b, s32 d, s32 n, u32 k)
{
    pp_st_u8(b, (u8)(pp_ld_s8(b) + d));
    s32 v = pp_ld_s8(b);
    if (v >= n) { pp_st_u8(b, 0); v = pp_ld_s8(b); }
    else if (v < 0) { pp_st_u8(b, (u8)(n - 1)); v = pp_ld_s8(b); }
    pp_st_s16(VAL(k), (s16)v);
}

/* the exit tail: screen sound, ambient sounds, set up = 0, the next state */
static void leave(u32 next)
{
    u32 h = pp_ld_u32(SND);
    if (h != 0) {
        CV(0x800B358Cu, "i", "sound_stop", 1, A(h));
        pp_st_u32(SND, 0);
    }
    CV(0x800B557Cu, "", "ambient_sounds_clear", 0);
    pp_st_u8(SETUP, 0);
    CV(0x800B5570u, "i", "func_800B5570", 1, A(next));
}

void fe_cheats_screen(void)
{
    PP_FRAME_ROM(fp, 0x20);
    s32 cur;
    if (pp_ld_s8(SETUP) == 0) {
        pp_st_s16(VAL(0), pp_ld_s8(0x8017A4D8u));
        pp_st_s16(VAL(1), pp_ld_s8(0x8013FECCu));
        pp_st_s16(VAL(2), pp_ld_s8(0x8013FECDu));
        pp_st_s16(VAL(4), pp_ld_s8(0x801403D0u));
        pp_st_s16(VAL(5), pp_ld_s8(0x801427A1u));
        pp_st_s16(VAL(6), pp_ld_s8(0x80142B00u));
        pp_st_s16(VAL(7), pp_ld_s8(0x80140418u));
        pp_st_s16(VAL(8), pp_ld_s8(0x8014061Au));
        pp_st_s16(VAL(9), pp_ld_s8(0x8013F2FCu));
        s32 b10 = pp_ld_s8(0x80142DB0u);
        s32 b20 = pp_ld_s8(0x801427A0u);
        pp_st_s16(VAL(10), (s16)(b10 == 2));
        pp_st_s16(VAL(11), pp_ld_s8(0x80143F1Cu));
        pp_st_s16(VAL(12), pp_ld_s8(0x8017A634u));
        pp_st_s16(VAL(17), pp_ld_s8(0x801407B0u));
        pp_st_s16(VAL(18), pp_ld_s8(0x801613ABu));
        s32 b19 = pp_ld_s8(0x801407D0u);
        pp_st_s16(VAL(20), (s16)b20);
        s32 v = pp_ld_s16(VAL(20));
        pp_st_s16(VAL(19), (s16)b19);
        if (v >= 9) pp_st_s16(VAL(20), 0);
        else if (v < 0) pp_st_s16(VAL(20), 8);
        CV(0x800B8374u, "", "particle_lifetime_set", 0);
        pp_st_u32(SND, CI(0x800B37E8u, "iiii", "sound_control", 4, A(0), A(0), A(0x803B3068u), A(1)));
        pp_st_u32(CURSOR, 0);
        pp_st_u32(EXITREQ, 0);
        pp_st_u32(CODEREC, 0x803B3460u + 0xA4u * pp_ld_u32(CURSOR));
        pp_st_f32(0x803B427Cu, 0.0f);
        pp_st_u32(0x803B4280u, 0);
        pp_st_u8(SETUP, 1);
    }
    u32 pad = pp_ld_u32(PAD);
    if (pad & 5) {
        (void)CI(0x80092360u, "iiii", "entity_flags_apply", 4, A((pad & 1) ? 0x2Eu : 0x26u), A(0), A(1), A(0));
        pad = pp_ld_u32(PAD);
        pp_st_u32(EXITREQ, 2);
    } else {
        u32 rep = pp_ld_u32(0x80149784u);
        if (rep & 0xC00) {
            if (rep & 0x400) {
                (void)CI(0x80092360u, "iiii", "entity_flags_apply", 4, A(0x28), A(0), A(1), A(0));
                cur = pp_ld_s32(CURSOR) - 1;
                pp_st_s32(CURSOR, cur);
                if (cur < 0) { cur = 0x14; pp_st_s32(CURSOR, cur); }
            } else {
                (void)CI(0x80092360u, "iiii", "entity_flags_apply", 4, A(0x27), A(0), A(1), A(0));
                cur = pp_ld_s32(CURSOR) + 1;
                pp_st_s32(CURSOR, cur);
                if (cur >= 0x15) { pp_st_s32(CURSOR, 0); cur = 0; }
            }
            pp_st_u32(CODEREC, (u32)cur * 0xA4u + 0x803B3460u);
            pp_st_f32(0x803B427Cu, 0.0f);
            pad = pp_ld_u32(PAD);
            pp_st_u32(0x803B4280u, 0);
        }
    }
    cur = pp_ld_s32(CURSOR);
    if ((pad & 0x3000) && pp_ld_s8(FLAG + (u32)cur) != 0) {
        s32 d = (pad & 0x1000) ? -1 : 1;
        pp_st_s32(fp + 0x1C, d);
        CV(0x800B5F88u, "i", "audio_doppler", 1, A(pad));
        cur = pp_ld_s32(CURSOR);
        d = pp_ld_s32(fp + 0x1C);
        if ((u32)cur < 0x15) {
            switch (cur) {   /* jump table 0x803B95BC */
            case 0: flip(0x8017A4D8u, 0); break;
            case 1: flip(0x8013FECCu, 1); break;
            case 2: flip(0x8013FECDu, 2); break;
            case 3: pp_st_s16(VAL(3), (s16)(pp_ld_s16(VAL(3)) ^ 1)); break;
            case 4: flip(0x801403D0u, 4); break;
            case 5: flip(0x801427A1u, 5); break;
            case 6: flip(0x80142B00u, 6); break;
            case 7: flip(0x80140418u, 7); break;
            case 8: flip(0x8014061Au, 8); break;
            case 9: flip(0x8013F2FCu, 9); break;
            case 10:
                if (pp_ld_s8(0x80142DB0u) == 0) pp_st_u8(0x80142DB0u, 2);
                else pp_st_u8(0x80142DB0u, 0);
                pp_st_s16(VAL(10), (s16)(pp_ld_s8(0x80142DB0u) == 2));
                break;
            case 11: step(0x80143F1Cu, d, 3, 11); break;
            case 12: step(0x8017A634u, d, 3, 12); break;
            case 13: case 14: case 15: case 16:
                pp_st_s16(VAL(cur), (s16)(pp_ld_s16(VAL(cur)) ^ 1));
                break;
            case 17: flip(0x801407B0u, 17); break;
            case 18: step(0x801613ABu, d, 4, 18); break;
            case 19: flip(0x801407D0u, 19); break;
            case 20: {
                u32 b = 0x801427A0u;
                s32 v = pp_ld_s8(b);
                if (v < 0x13) pp_st_u8(b, 0);
                else pp_st_u8(b, (u8)(v - 0x12));
                pp_st_u8(b, (u8)(pp_ld_s8(b) + d));
                v = pp_ld_s8(b);
                if (v >= 9) { pp_st_u8(b, 0); v = pp_ld_s8(b); }
                else if (v < 0) { pp_st_u8(b, 8); v = pp_ld_s8(b); }
                pp_st_s16(VAL(20), (s16)v);
                if (v != 0) pp_st_u8(b, (u8)(v + 0x12));
                break;
            }
            }
        }
    }
    if (pp_ld_s8(FLAG + (u32)cur) == 0) {
        s32 v0 = (s32)CI(0x8038F648u, "", "fe_cheats_code_match", 0);
        pp_st_u8(FLAG + (u32)pp_ld_s32(CURSOR), (u8)v0);
    }
    if (pp_ld_s8(0x80157244u) != 0) leave(4);
    else if (pp_ld_u32(EXITREQ) != 0) leave(0x10);
}

#define RET0 PPRet r; memset(&r, 0, sizeof r)
static PPRet t_cheats(const PPArg *a) { RET0; (void)a; fe_cheats_screen(); return r; }
static const PPPortInfo ch_8039C910 = { "fe_cheats_screen", 0x8039C910u, "", 'v', 32, t_cheats, 'A' };
const PPPortInfo *const fe10_cheats_entries[] = { &ch_8039C910, NULL };

/* OVERRIDE (hand decompilation) — wave2/loop.
 *   function : results_standings_text   ROM addr 0x800F0914   size 1584 bytes
 *   source   : written by hand from the ROM disassembly (tools/port2/loop/mdis2.py
 *              results_standings_text); no C existed anywhere (decomp src/, cloud/, work/).
 *   what     : results/standings table text — for the 5 rows at 0x80143F20 (10 bytes
 *              each) pick a name pointer (0x80143FE0[i]) and format a m:ss.mmm time
 *              with func_80004990 (sprintf-like; formats at 0x8012060C/0x8012061C);
 *              rows without an entry (-1) get a random name (table 0x801147C8, 55
 *              entries) and a random time; then refresh the title box 0x80149778.
 *   FPU      : IDO float->unsigned sequence (cvt.w.s under RM=toward-zero, Invalid
 *              -> bias by 2^31, negative -> 0xFFFFFFFF) as w2_f2u(); all arithmetic
 *              single precision (mul.s/div.s/add.s).
 *   IPA      : slot_state_setup (0x800B4200) takes its argument in $s2.
 * Bar: behavioural identity with the ROM (game/tests/oracle_loop/test.sh oracle). */
#include "pp_rt.h"

/* IDO cvt.w.s-based float -> u32 (see header) */
static u32 w2_f2u(f32 x)
{
    if (x > -2147483648.0f && x < 2147483648.0f) {
        s32 r = (s32)x;                      /* trunc toward zero */
        return r < 0 ? 0xFFFFFFFFu : (u32)r;
    }
    f32 y = x - 2147483648.0f;               /* sub.s */
    if (y > -2147483648.0f && y < 2147483648.0f)
        return (u32)(s32)y | 0x80000000u;
    return 0xFFFFFFFFu;
}

static u32 w2_rand(u32 s) { return s * 0x41C64E6Du + 0x3039u; }

void pp_results_standings_text(void);

/* results_standings_text @ 0x800F0914: hand decompiled (wave2/loop) */
void pp_results_standings_text(void)
{
    s32 mirror = pp_ld_s8(0x80152570u);
    s32 track = pp_ld_s8(0x8014978Cu);
    pp_st_s16(0x80142528u, (s16)((mirror ? 6 : 0) + track));
    s32 kind = pp_ld_s8(0x801148D0u);
    s32 row = pp_ld_s16(0x80142528u);
    u32 ent = 0x80151690u + (u32)(row * 60) + (u32)(kind * 20);          /* $s3 */
    u32 tim = 0x80150F88u + (u32)(row * 96) + (u32)(kind * 20) + 4u;     /* $s4 */
    f32 t = pp_ld_f32(0x8002E870u + (u32)((mirror ? 0x13 : 0) * 4) + (u32)(track * 4));
    u32 seed = w2_f2u(t * pp_ld_f32(0x801245B4u));
    if (kind == 1) {
        seed = w2_rand(seed);
        s32 m = (s32)((seed >> 16) & 0x7FFF) % 2000;
        t = t + (1.0f + (f32)m / 1000.0f);
    }
    u32 name = 0x80143FE0u;                                              /* $s0 */
    for (u32 txt = 0x80143F20u; txt != 0x80143F52u; txt += 10, name += 4, tim += 4, ent += 4) {
        s32 e = pp_ld_s32(ent);
        u32 fmt, secs, ms;
        if (e == -1) {
            seed = w2_rand(seed);
            pp_st_u32(name, pp_ld_u32(0x801147C8u + (u32)((s32)((seed >> 16) & 0x7FFF) % 55 * 4)));
            seed = w2_rand(seed);
            t = t + (f32)((s32)((seed >> 16) & 0x7FFF) % 1000) / 1000.0f;
            secs = w2_f2u(t);
            ms = w2_f2u(t * 1000.0f) % 1000u;
            fmt = 0x8012060Cu;
        } else {
            if ((u32)e < 0x15u) pp_st_u32(name, (u32)(e * 13) + 0x80151968u);
            else pp_st_u32(name, pp_ld_u32((u32)e) + 0x14u);
            t = pp_ld_f32(tim);
            secs = w2_f2u(t);
            seed = secs;
            ms = w2_f2u(t * 1000.0f) % 1000u;
            fmt = 0x8012061Cu;
        }
        pp_call_v(0x80004990u, "iiiii", "func_80004990", 5, pp_ai(txt), pp_ai(fmt), pp_ai(secs / 60u),
                  pp_ai(secs % 60u), pp_ai(ms));
    }
    const u32 s = 0x80149778u;
    if (pp_ld_u32(s) == 0) return;
    pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(0x801461D0u), pp_ai(0), pp_ai(1));
    pp_call_i(0x800B4200u, "i", "text_font_set", 1, pp_ai(0xDu));          /* IPA: $s2 */
    pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(0x801461D0u), pp_ai(0), pp_ai(0));
    u32 g = 0x8017A4E0u;
    u32 tab = pp_ld_u32(g + 0x10) + pp_ld_u16(pp_ld_u32(g + 0xC) + 0x36) * 4u;
    u32 obj = pp_ld_u32(tab + (u32)(pp_ld_s8(0x801148D0u) * 4));
    s32 width = (s32)pp_call_i(0x800B3FA4u, "ii", "text_width", 2, pp_ai(obj), pp_ai((u32)-1));
    s32 sum = (s32)pp_call_i(0x800B3F50u, "", "text_line_height", 0);
    s32 half = width / 2;
    pp_call_v(0x800B39BCu, "iiiii", "ui_box_move", 5, pp_ai(pp_ld_u32(s)), pp_ai((u32)(0x98 - half)),
              pp_ai(6), pp_ai((u32)(half + 0xA8)), pp_ai((u32)(sum + 0xE)));
}

PPRet pp_thunk_results_standings_text(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_results_standings_text();
    return r;
}
const PPPortInfo pp_info_results_standings_text = { "results_standings_text", 0x800F0914u, "", 'v', 32, pp_thunk_results_standings_text, 'o' };

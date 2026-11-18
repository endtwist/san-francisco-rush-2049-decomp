/*
 * results_standings_text — fills the standings table text of the results screen.
 *
 * For the 5 rows at 0x80143F20 (10 bytes each) it picks the name pointer (0x80143FE0[i]) and formats a m:ss.mmm time with sprintf (formats at 0x8012060C and 0x8012061C). Rows without an entry (-1) get a random
 * name (table 0x801147C8, 55 entries) and a random time. It then refreshes the title box 0x80149778.
 *
 * ROM: 0x800F0914 (1584 bytes)
 */
#include "pp_rt.h"
#include "state.h"
#include "rom_calls.h"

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
    s32 mirror = LD(hhigh);
    s32 track = LD(g_track_index);
    ST(g_results.records_group, (s16)((mirror ? 6 : 0) + track));
    s32 kind = LD(g_results.record_kind);
    s32 row = LD(g_results.records_group);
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
    if (LD(g_results.title_box) == 0) return;
    rom_osRecvMesg(0x801461D0u, 0, 1);
    text_font_set(0xDu);          /* IPA: $s2 */
    rom_osSendMesg(0x801461D0u, 0, 0);
    u32 g = 0x8017A4E0u;
    u32 tab = pp_ld_u32(g + 0x10) + pp_ld_u16(pp_ld_u32(g + 0xC) + 0x36) * 4u;
    u32 obj = pp_ld_u32(tab + (u32)(LD(g_results.record_kind) * 4));
    s32 width = text_width(obj, -1);
    s32 sum = text_line_height();
    s32 half = width / 2;
    ui_box_move(LD(g_results.title_box), 0x98 - half, 6, half + 0xA8, sum + 0xE);
}

PPRet pp_thunk_results_standings_text(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_results_standings_text();
    return r;
}
const PPPortInfo pp_info_results_standings_text = { "results_standings_text", 0x800F0914u, "", 'v', 32, pp_thunk_results_standings_text, 'o' };

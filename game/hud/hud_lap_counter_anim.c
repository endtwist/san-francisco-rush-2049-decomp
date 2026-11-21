/*
 * hud_lap_counter_anim — draws each player's lap counter.
 *
 * Skipped in the debug state, outside a running race (0x400000), in race kinds 1 and 5 and when 0x8016137C is zero. Otherwise it draws, for every
 * player other than the team player (0x80152734) and those finished, a text string (string block at 0x8017A4E0, +0x338, via the text print call)
 * twice, shadow in colour 0 then colour 1, at the anchor from 0x80115DA8, with font 11 (one player) or 12.
 *
 * ROM: 0x80107EDC (632 bytes)
 * Native: the anchors are the rodata table at 0x80115DA8 (per player count a row of four {x, y} pairs, 32 bytes) compiled in (lap_xy; dc-const holds its words); the lap format string is the
 * language table entry +0x338, handed on as its address to the text printf callee.
 *
 * dc-const: 80115DA8=00000118,80115DAC=00000022,80115DB0=00000000,80115DB4=00000000,80115DB8=00000000,80115DBC=00000000,80115DC0=00000000,80115DC4=00000000,80115DC8=000000D2,80115DCC=00000018,80115DD0=000000D2,80115DD4=00000086,80115DD8=00000000,80115DDC=00000000,80115DE0=00000000,80115DE4=00000000,80115DE8=00000084,80115DEC=00000018,80115DF0=000000BC,80115DF4=00000018,80115DF8=00000084,80115DFC=00000086,80115E00=00000000,80115E04=00000000,80115E08=00000084,80115E0C=00000018,80115E10=000000BC,80115E14=00000018,80115E18=00000084,80115E1C=000000BA,80115E20=000000BC,80115E24=000000BA
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_str.h"
#include "rom_calls.h"
#include "render/rdl_text.h"

void pp_text_printf(s32 x, s32 y, const u8 *fmt, const RdlArg *args);

s32 pp_hud_lap_counter_anim(s32 arg0);

/* the anchor of each player's lap counter, by the number of players (0x80115DA8 + 32 * (players - 1) + 8 * player) */
static const s32 lap_xy[4][4][2] = {
    { { 280, 34 }, { 0, 0 }, { 0, 0 }, { 0, 0 } },
    { { 210, 24 }, { 210, 134 }, { 0, 0 }, { 0, 0 } },
    { { 132, 24 }, { 188, 24 }, { 132, 134 }, { 0, 0 } },
    { { 132, 24 }, { 188, 24 }, { 132, 186 }, { 188, 186 } },
};

s32 pp_hud_lap_counter_anim(s32 arg0)
{
    s32 i;

    (void)arg0;
    if ((gstate & 8) || !(gstate & 4194304) || game_mode == 1 || game_mode == 5 || hud_options.show_lap_place_counters == 0)
        return 1;
    text_depth_set(0.0f);
    justify_v = 3;
    justify = 1;
    if (nplayers == 1) {
        rom_osRecvMesg(0x801461D0u, 0, 1);
        text_font_set(11);
        rom_osSendMesg(0x801461D0u, 0, 0);
    } else {
        rom_osRecvMesg(0x801461D0u, 0, 1);
        text_font_set(12);
        rom_osSendMesg(0x801461D0u, 0, 0);
    }
    for (i = 0; i < nplayers; i++) {
        s32 x, y;
        const RdlArg lap_args[] = { { 'i', { .i = cars[i].laps_7E8 + 1 } }, { 'i', { .i = total_laps } }, { 0, { .i = 0 } } };

        if (total_laps == cars[i].laps_7E8)
            continue;
        if (game_car[i].place_locked_EF == 1)
            continue;
        x = lap_xy[nplayers - 1][i][0];
        y = lap_xy[nplayers - 1][i][1];
        text_color_set(0);
        pp_text_printf((s32)(s16)(x + 1), (s32)(s16)(y + 1), nat_str_entry(lang_text.strs, 824), lap_args);
        text_color_set(1);
        pp_text_printf((s32)(s16)x, (s32)(s16)y, nat_str_entry(lang_text.strs, 824), lap_args);
    }
    justify_v = 3;
    justify = 0;
    text_depth_set(-1.0f);
    return 1;
}

PPRet pp_thunk_hud_lap_counter_anim(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_hud_lap_counter_anim((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_hud_lap_counter_anim = { "hud_lap_counter_anim", 0x80107EDCu, "i", 'i', 32, pp_thunk_hud_lap_counter_anim, 'g' };

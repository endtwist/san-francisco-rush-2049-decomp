/* OVERRIDE (hand decompilation) — wave2/loop.
 *   function : options_menu_input   ROM addr 0x800DB1E0   size 1400 bytes
 *   source   : written by hand from the ROM disassembly (tools/port2/loop/mdis2.py
 *              options_menu_input); no C existed anywhere.
 *   what     : options-menu input step: pick the pressed/held pad masks (attract
 *              vs. player pad), move the cursor 0x80116D9C up/down over the 14 rows
 *              skipping rows whose 0x80116D14 entry is 0, clamp the scroll offset
 *              0x80149DA2, toggle the option byte of the current row on left/right
 *              (14-way jump table at 0x80124248: row 0 cycles 0x8013FEC8 in 0..5 and
 *              applies it, the rest flip a byte of 0x80146108), then the common
 *              per-frame calls and the exit path (options_menu_leave + pause_panel_setup(1)).
 * Bar: behavioural identity with the ROM (game/tests/oracle_loop/test.sh oracle). */
#include "pp_rt.h"

#define W2_MODE   0x801174B4u
#define W2_CURSOR 0x80116D9Cu
#define W2_OPT    0x80146108u

void pp_options_menu_input(void);

/* options_menu_input @ 0x800DB1E0: hand decompiled (wave2/loop) */
void pp_options_menu_input(void)
{
    u32 pressed, held;
    if (pp_ld_u32(W2_MODE) & 0x7C03FFFEu) {
        held = pp_ld_u32(0x8015694Cu);
        pressed = pp_ld_u32(0x80149784u);
    } else {
        s32 p = pp_ld_s32(0x8015698Cu);
        held = pp_ld_u32(0x80156998u + (u32)(p * 4));
        pressed = pp_ld_u32(0x80143A00u + (u32)(p * 4));
    }
    if (pp_ld_s8(0x80116D94u) == 0) pp_call_v(0x800DABDCu, "", "options_menu_setup", 0);
    if (held & 5) {
        pp_call_v(0x800B5FC4u, "i", "resource_type_select", 1, pp_ai(held));
        pp_st_s32(0x80116DA0u, 2);
    } else if (pressed & 0x400) {
        pp_call_v(0x800B5F4Cu, "i", "audio_distance_atten", 1, pp_ai(pressed));
        s32 v = pp_ld_s16(W2_CURSOR) - 1;
        for (;;) {
            pp_st_s16(W2_CURSOR, (s16)v);
            v = pp_ld_s16(W2_CURSOR);
            if (v < 0) { pp_st_s16(W2_CURSOR, 13); v = pp_ld_s16(W2_CURSOR); }
            if (pp_ld_u32(0x80116D14u + (u32)(v * 4)) != 0) break;
            v = v - 1;
        }
    } else if (pressed & 0x800) {
        pp_call_v(0x800B5F4Cu, "i", "audio_distance_atten", 1, pp_ai(pressed));
        s32 v = pp_ld_s16(W2_CURSOR) + 1;
        for (;;) {
            pp_st_s16(W2_CURSOR, (s16)v);
            v = pp_ld_s16(W2_CURSOR);
            if (v >= 14) { pp_st_s16(W2_CURSOR, 0); v = pp_ld_s16(W2_CURSOR); }
            if (pp_ld_u32(0x80116D14u + (u32)(v * 4)) != 0) break;
            v = v + 1;
        }
    }
    /* scroll offset: centre the cursor in a window of `rows`, clamp to [0, 14-rows] */
    s32 rows = pp_ld_s16(0x80149B84u);
    const u32 sc = 0x80149DA2u;
    s32 want = pp_ld_s16(W2_CURSOR) - rows / 2;
    s32 v = pp_ld_s16(sc);
    if (v < want) { pp_st_s16(sc, (s16)want); v = pp_ld_s16(sc); }
    if (want < v) { pp_st_s16(sc, (s16)want); v = pp_ld_s16(sc); }
    if (14 - rows < v) { pp_st_s16(sc, (s16)(14 - rows)); v = pp_ld_s16(sc); }
    if (v < 0) pp_st_s16(sc, 0);
    if (held & 0x3000) {
        s32 dir = (held & 0x1000) ? -1 : 1;
        pp_call_v(0x800B5F88u, "ii", "audio_doppler", 2, pp_ai(held), pp_ai((u32)dir));
        u32 row = pp_ld_u16(W2_CURSOR);
        static const u8 flag_off[14] = { 0, 0x0A, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 0x12, 0x0B };
        if (row == 0) {
            const u32 lv = 0x8013FEC8u;
            pp_st_s16(lv, (s16)(pp_ld_s16(lv) + dir));
            s32 x = pp_ld_s16(lv);
            if (x < 0) { pp_st_s16(lv, 5); x = pp_ld_s16(lv); }
            else if (x >= 6) { pp_st_s16(lv, 0); x = pp_ld_s16(lv); }
            pp_st_s8(W2_OPT + 0x10, (s8)x);
            pp_st_s8(W2_OPT + 0x11, 1);
            pp_call_v(0x800A510Cu, "", "lang_update", 0);
        } else if (row == 1) {
            pp_st_s8(W2_OPT + 0x0A, (s8)(pp_ld_s8(W2_OPT + 0x0A) == 0));
        } else if (row < 14) {
            u32 a = W2_OPT + flag_off[row];
            pp_st_s8(a, (s8)(pp_ld_s8(a) ^ 1));
        }
        if ((pp_ld_u32(W2_MODE) & 0x7C03FFFEu) == 0) pp_call_v(0x800C9BE0u, "", "init_state_begin", 0);
    }
    pp_call_v(0x800DA2C0u, "", "options_menu_anim", 0);
    if (pp_ld_u32(W2_MODE) & 0x7C0000u) {
        u32 e = 0x80156CF0u + (u32)(pp_ld_s32(0x8015698Cu) * 16);
        s32 none = pp_ld_s8(e) == 0;
        if (none != pp_ld_s8(0x80116DA8u)) {
            pp_st_s8(0x80116DA8u, (s8)(pp_ld_s8(e) == 0));
            pp_call_v(0x800DA174u, "", "time_result_display", 0);
        }
    }
    if (pp_ld_s8(0x80157244u) != 0) {
        pp_call_v(0x800DA0BCu, "", "options_menu_leave", 0);
        if (pp_ld_u32(W2_MODE) & 0x7C03FFFEu) pp_st_s32(0x801174B8u, 4);
        else pp_call_v(0x800B4FB0u, "i", "pause_panel_setup", 1, pp_ai(1));
    } else if (pp_ld_s32(0x80116DA0u) != 0) {
        pp_call_v(0x800DA0BCu, "", "options_menu_leave", 0);
        if (pp_ld_u32(W2_MODE) & 0x7C03FFFEu) pp_st_s32(0x801174B8u, 16);
        else pp_call_v(0x800B4FB0u, "i", "pause_panel_setup", 1, pp_ai(1));
    }
}

PPRet pp_thunk_options_menu_input(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_options_menu_input();
    return r;
}
const PPPortInfo pp_info_options_menu_input = { "options_menu_input", 0x800DB1E0u, "", 'v', 32, pp_thunk_options_menu_input, 'o' };

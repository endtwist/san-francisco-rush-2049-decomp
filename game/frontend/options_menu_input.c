/*
 * options_menu_input — one input step of the options menu.
 *
 * Picks the pressed and held masks (the attract-mode words in demo states, otherwise the current player's pad), moves the cursor 0x80116D9C up and down over the 14 rows, skipping rows whose
 * enable byte (0x80116D14) is 0, keeps the scroll offset 0x80149DA2 in range, and on left or right changes the row's option: row 0 cycles the language (0x8013FEC8, 0..5) and applies it, the other
 * rows flip a byte of the option table 0x80146108. Then runs the common per-frame calls; on exit it runs options_menu_leave and pp_pause_panel_setup(1).
 *
 * ROM: 0x800DB1E0 (1400 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat_language.h"
#include "native/nat.h"
#include "native/nat_idx.h"
#include "rom_calls.h"
#include "modes/modes.h"
void pp_lang_update(void);
void pp_options_menu_leave(void);
void pp_options_menu_anim(void);
void pp_options_menu_setup(void);
void pp_menu_input_sound_updown(s32 arg0);
void pp_menu_input_sound_play(s32 arg0);
void pp_pause_panel_setup(s32 kind);

#define MODE_ATTRACT_MASK 0x7C03FFFEu   /* the game states that run the options menu from the attract demo */

void pp_options_menu_input(void);
void pp_menu_input_sound_leftright(s32 input);   /* audio/menu_input_sound_leftright.c */
void pp_options_title_box_place(void);           /* options_title_box_place.c */

/* the option byte that row `row` (2..13) flips on left or right */
static s8 *option_flag_of_row(u32 row)
{
    switch (row) {
    case 2: return &options.value;
    case 3: return &options.radar_on;
    case 4: return &options.clock_on;
    case 5: return &options.countdown_clock_on;
    case 6: return &options.tach_on;
    case 7: return &options.speedo_on;
    case 8: return &options.odometer_on;
    case 9: return &options.counters_on;
    case 10: return &options.shifter_on;
    case 11: return &options.metric;
    case 12: return &options.wrong_way_on;
    default: return &options.coin_display;    /* row 13 */
    }
}

/* options_menu_input @ 0x800DB1E0: hand decompiled (wave2/loop) */
void pp_options_menu_input(void)
{
    u32 pressed, held;
    s32 v;
    s32 rows;
    s32 want;

    if (gstate & MODE_ATTRACT_MASK) {
        held = any_edge;
        pressed = any_repeat;
    } else {
        s32 p = unk_8015698C;
        held = unk_80156998[nat_idx(p, 4)];
        pressed = repeat[nat_idx(p, 4)].buttons;
    }
    if (options_menu.built == 0) {
        pp_options_menu_setup();
    }
    if (held & 5) {
        pp_menu_input_sound_play(held);
        unk_80116DA0 = 2;
    } else if (pressed & 0x400) {
        pp_menu_input_sound_updown(pressed);
        v = cursor_116D9C - 1;
        for (;;) {
            cursor_116D9C = (s16)v;
            v = cursor_116D9C;
            if (v < 0) {
                cursor_116D9C = 13;
                v = cursor_116D9C;
            }
            if (options_menu_rows[nat_idx(v, 14)].enabled != 0) {
                break;
            }
            v = v - 1;
        }
    } else if (pressed & 0x800) {
        pp_menu_input_sound_updown(pressed);
        v = cursor_116D9C + 1;
        for (;;) {
            cursor_116D9C = (s16)v;
            v = cursor_116D9C;
            if (v >= 14) {
                cursor_116D9C = 0;
                v = cursor_116D9C;
            }
            if (options_menu_rows[nat_idx(v, 14)].enabled != 0) {
                break;
            }
            v = v + 1;
        }
    }
    /* scroll offset: centre the cursor in a window of `rows`, clamp to [0, 14-rows] */
    rows = options_menu_80149B84.visible_rows;
    want = cursor_116D9C - rows / 2;
    v = options_menu_80149B84.scroll;
    if (v < want) {
        options_menu_80149B84.scroll = (s16)want;
        v = options_menu_80149B84.scroll;
    }
    if (want < v) {
        options_menu_80149B84.scroll = (s16)want;
        v = options_menu_80149B84.scroll;
    }
    if (14 - rows < v) {
        options_menu_80149B84.scroll = (s16)(14 - rows);
        v = options_menu_80149B84.scroll;
    }
    if (v < 0) {
        options_menu_80149B84.scroll = 0;
    }
    if (held & 0x3000) {
        s32 dir = (held & 0x1000) ? -1 : 1;
        u32 row;

        pp_menu_input_sound_leftright((s32)held);
        row = (u16)cursor_116D9C;
        if (row == 0) {
            s32 x;

            nat_language_set((s16)(nat_language_get() + dir));
            x = nat_language_get();
            if (x < 0) {
                nat_language_set(5);
                x = nat_language_get();
            } else if (x >= 6) {
                nat_language_set(0);
                x = nat_language_get();
            }
            options.language = (s8)x;
            unk_80146119 = 1;
            pp_lang_update();
        } else if (row == 1) {
            options.player_arrows = (s8)(options.player_arrows == 0);
        } else if (row < 14) {
            s8 *flag = option_flag_of_row(row);

            *flag = (s8)(*flag ^ 1);
        }
        if ((gstate & MODE_ATTRACT_MASK) == 0) {
            init_state_begin();
        }
    }
    pp_options_menu_anim();
    if (gstate & 0x7C0000u) {
        s32 none = pads[nat_idx(unk_8015698C, 4)].connected == 0;

        if (none != options_menu.controller_removed) {
            options_menu.controller_removed = (s8)(pads[nat_idx(unk_8015698C, 4)].connected == 0);
            pp_options_title_box_place();
        }
    }
    if (abort_flag != 0) {
        pp_options_menu_leave();
        if (gstate & MODE_ATTRACT_MASK) {
            gstate_next = 4;
        } else {
            pp_pause_panel_setup(1);
        }
    } else if (unk_80116DA0 != 0) {
        pp_options_menu_leave();
        if (gstate & MODE_ATTRACT_MASK) {
            gstate_next = 16;
        } else {
            pp_pause_panel_setup(1);
        }
    }
}

PPRet pp_thunk_options_menu_input(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_options_menu_input();
    return r;
}
const PPPortInfo pp_info_options_menu_input = { "options_menu_input", 0x800DB1E0u, "", 'v', 32, pp_thunk_options_menu_input, 'o' };

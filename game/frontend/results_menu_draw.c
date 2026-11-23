/*
 * results_menu_draw — draws the results screen of the current game mode.
 *
 * Selects depth 0 and justify (1, 3), draws the title (text table 0x8017A4E4 +0xFC) with font 13 and then the enabled menu rows (results_menu_row_enabled) with font 10, and calls the per-mode table: stunt
 * (results_standings_stunt_draw) or battle (results_standings_battle_draw).
 *
 * Native form: the language text tables are pointers into the byte run lang_data (lang_text_parse); the strings are the entries nat_str_entry names.
 *
 * ROM: 0x8010221C (548 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_str.h"
#include "native/nat_locks.h"
#include "rom_calls.h"
s16 pp_text_line_height(void);
void pp_results_standings_race_draw(void);
void pp_text_draw(s16 x, s16 y, const u8 *object);
void battle_results_draw(void);    /* frontend/fe10_ptend.c: the battle standings table */
void pp_results_standings_stunt_draw(void);
s32 pp_text_font_set(s32 selection);
void pp_text_depth_set(f32 value);
void pp_text_color_set(s32 mode);
s32 pp_results_menu_row_enabled(s32 row);

void pp_results_menu_draw(void);

void pp_results_menu_draw(void)
{
    s32 i;
    s32 x;
    s32 y;

    pp_text_depth_set(0.0f);
    justify_v = 3;
    justify = 1;
    nat_font_set_locked(13);
    pp_text_color_set(1);
    x = results_menu_x;
    y = results_menu_y;
    pp_text_draw((s16)x, (s16)y, nat_str_entry(lang_text.strs, 0xFC));
    y = 0x76;
    nat_font_set_locked(10);
    for (i = 0; i != 7; i++) {
        const u8 *str;
        if (pp_results_menu_row_enabled(i) == 0)
            continue;
        str = nat_str_entry(lang_text.strings, (u32)nat_be16(lang_text.header, 0x5A) * 4u + (u32)i * 4u);
        if (i == 0) {
            s32 m = game_mode;
            if (m != 4 && m != 6)
                str = nat_str_entry(lang_text.strs, 0);
        }
        pp_text_color_set(i == results_menu.selected ? 0x16 : 1);
        pp_text_draw((s16)x, (s16)y, str);
        y = (s16)(y + pp_text_line_height());
    }
    justify_v = 3;
    justify = 0;
    pp_text_depth_set(-1.0f);
    switch (game_mode) {
    case 0: case 2: case 3: case 5:
        pp_results_standings_race_draw();
        break;
    case 4:
        pp_results_standings_stunt_draw();
        break;
    case 6:
        battle_results_draw();
        break;
    default:
        break;
    }
}

PPRet pp_thunk_results_menu_draw(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_results_menu_draw();
    return r;
}
const PPPortInfo pp_info_results_menu_draw = { "results_menu_draw", 0x8010221Cu, "", 'v', 32, pp_thunk_results_menu_draw, 'o' };

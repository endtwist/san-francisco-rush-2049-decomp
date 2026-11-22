/*
 * results_menu_draw — draws the results screen of the current game mode.
 *
 * Selects depth 0 and justify (1, 3), draws the title (text table 0x8017A4E4 +0xFC) with font 13 and then the enabled menu rows (results_menu_row_enabled) with font 10, and calls the per-mode table: stunt
 * (results_standings_stunt_draw) or battle (results_standings_battle_draw).
 *
 * Native form: the language text tables are pointers into the byte run lang_data (lang_text_parse); a table entry is a big-endian word that
 * holds the N64 address of a string, which is what the text callee takes, so entries are read as words and handed on unchanged.
 *
 * ROM: 0x8010221C (548 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "rom_calls.h"
s16 pp_text_line_height(void);
void pp_results_standings_race_draw(void);
void pp_results_standings_stunt_draw(void);
s32 pp_text_font_set(s32 selection);
void pp_text_depth_set(f32 value);
void pp_text_color_set(s32 mode);
s32 pp_results_menu_row_enabled(s32 row);

void pp_results_menu_draw(void);

/* a word / halfword of a language table, `off` bytes from its start; the table lies inside the language data */
static const u8 *lang_at(const void *table, u32 off, u32 size)
{
    const u8 *p = (const u8 *)table;
    if (p < lang_data || (size_t)(p - lang_data) + off + size > sizeof lang_data)
        pp_fault("language table access outside the language data", off);
    return p + off;
}
static u32 lang_word(const void *table, u32 off)
{
    const u8 *p = lang_at(table, off, 4);
    return ((u32)p[0] << 24) | ((u32)p[1] << 16) | ((u32)p[2] << 8) | p[3];
}
static u32 lang_half(const void *table, u32 off)
{
    const u8 *p = lang_at(table, off, 2);
    return ((u32)p[0] << 8) | p[1];
}

void pp_results_menu_draw(void)
{
    s32 i;
    s32 x;
    s32 y;

    pp_text_depth_set(0.0f);
    justify_v = 3;
    justify = 1;
    rom_osRecvMesg(0x801461D0u, 0, 1);
    pp_text_font_set(13);
    rom_osSendMesg(0x801461D0u, 0, 0);
    pp_text_color_set(1);
    x = unk_80114724;
    y = unk_80114725;
    text_draw((s32)(s16)x, (s32)(s16)y, lang_word(lang_text.strs, 0xFC));
    y = 0x76;
    rom_osRecvMesg(0x801461D0u, 0, 1);
    pp_text_font_set(10);
    rom_osSendMesg(0x801461D0u, 0, 0);
    for (i = 0; i != 7; i++) {
        u32 str;
        if (pp_results_menu_row_enabled(i) == 0)
            continue;
        str = lang_word(lang_text.strings, lang_half(lang_text.header, 0x5A) * 4u + (u32)i * 4u);
        if (i == 0) {
            s32 m = game_mode;
            if (m != 4 && m != 6)
                str = lang_word(lang_text.strs, 0);
        }
        pp_text_color_set(i == results_menu.selected ? 0x16 : 1);
        text_draw((s32)(s16)x, (s32)(s16)y, str);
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
        results_standings_battle_draw();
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

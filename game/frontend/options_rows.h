/*
 * options_rows.h -- the text of the rows of the options list, shared by the options screen (options_screen_draw.c) and the HUD options list
 * (options_hud_list_draw.c).
 *
 * ROM: none (header)
 */
#ifndef OPTIONS_ROWS_H
#define OPTIONS_ROWS_H
#include "native/types.h"
#include "native/nat_bounds.h"
#include "native/nat_language.h"
#include "native/lang_table.h"

#define OPTIONS_ROW_COUNT 14

/* The text an option value selects: the entry of the language table (lang_text.strings) at the value plus the table's string offset. */
static inline const char *options_value_text(s32 value)
{
    return (const char *)lang_table_string(lang_text.strings, (u32)(value + nat_be16(lang_text.header, 32)) * 4u);
}

/* The label of option row `index`: its string of the language table (PLAYER ARROWS, LAP TIMES, ...). */
static inline const char *options_row_label(s32 index)
{
    static const u8 entry[OPTIONS_ROW_COUNT] = { 25, 13, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 26, 14 };

    return (const char *)lang_table_string(lang_text.strs, (u32)entry[nat_index(index, OPTIONS_ROW_COUNT, __LINE__)] * 4u);
}

/* The value text of option row `index`: the language name for row 0, otherwise the on / off style string of the option. */
static inline const char *options_row_value(s32 index)
{
    switch (index) {
    case 0: return (const char *)language_names[nat_index(nat_language_get(), 6, __LINE__)].text;
    case 1: return options_value_text(options.player_arrows);
    case 2: return options_value_text(options.value);
    case 3: return options_value_text(options.radar_on);
    case 4: return options_value_text(options.clock_on);
    case 5: return options_value_text(options.countdown_clock_on);
    case 6: return options_value_text(options.tach_on);
    case 7: return options_value_text(options.speedo_on);
    case 8: return options_value_text(options.odometer_on);
    case 9: return options_value_text(options.counters_on);
    case 10: return options_value_text(options.shifter_on);
    case 11: return options_value_text(options.metric);
    case 12: return options_value_text(options.wrong_way_on);
    default: return options_value_text(options.coin_display);
    }
}

#endif

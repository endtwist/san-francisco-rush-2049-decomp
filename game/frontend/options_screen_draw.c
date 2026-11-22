/*
 * options_screen_draw — draw callback of the options screen.
 *
 * In list mode (0x80116D0C == 1) it only draws the HUD options list. Otherwise it draws, with font 13 under the text lock, the title and the visible rows with options_row_draw, the CONTROLLER n REMOVED
 * warning and the fade.
 *
 * ROM: 0x8010AEAC (1652 bytes)
 * Native: the 128-byte frame buffer is a local array (nat_frame_local); the option values are the members of options (value_text: the language table entry the value selects), the row flags are
 * options_menu_rows[].enabled, the scroll window is options_menu_80149B84, the language is nat_language_get(). The format string 0x80121018 is the ROM string "CONTROLLER %d %s", handed
 * to the text sprintf callee as its address.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_host.h"
#include "native/nat_buf.h"
#include "native/nat_bounds.h"
#include "native/nat_language.h"
#include "native/nat_str.h"
#include "render/rdl_text.h"
#include "rom_calls.h"
void pp_options_hud_list_draw(void);

s32 pp_text_font_set(s32 selection);
void pp_text_color_set(s32 mode);
void pp_text_depth_set(f32 value);
s16 pp_text_line_height(void);
void pp_text_shadow_set(u32 first, u32 second);
void (screen_fade_set)(f32 amount);

s32 pp_options_screen_draw(u32 state);
void pp_options_row_draw(s32 index, s32 x, s32 y, const char *label, const char *value);
void pp_text_draw(s16 x, s16 y, const u8 *object);
s32 pp_text_width(const u8 *str, s16 maxlen);
s32 pp_text_sprintf(u8 *dst, const u8 *fmt, const RdlArg *args);

/* the value text of a row: the word of the string table (lang_text.strings) at the option's value plus the table's string offset */
static const char *value_text(s32 value)
{
    return (const char *)nat_str_entry(lang_text.strings, (u32)(value + nat_be16(lang_text.header, 32)) * 4u);
}

s32 pp_options_screen_draw(u32 state)
{
    u8 buf[128];
    s32 index;
    s32 y;
    s16 visible;
    const u8 *label;

    (void)state;
    if (options_menu.list_mode == 1) {
        pp_options_hud_list_draw();
        return 1;
    }
    memset(buf, 0, sizeof buf);
    pp_text_depth_set(0.0f);
    nat_text_lock_take();
    pp_text_font_set(13);
    nat_text_lock_give();
    pp_text_color_set(1);
    if ((gstate & 8126464) && options_menu.controller_removed) {
        const RdlArg args[] = { { 'i', { .i = (s32)(unk_8015698C + 1) } }, { 'p', { .p = nat_str_entry(lang_text.strs, 233 * 4u) } }, { 0, { 0 } } };

        pp_text_sprintf(buf, fmt_options_title, args);
        pp_text_draw((s16)(160 - ((u32)pp_text_width(buf, (s16)-1) >> 1)), 10, buf);
    } else {
        label = nat_str_entry(lang_text.strs, 50 * 4u);
        pp_text_draw((s16)(160 - ((u32)pp_text_width(label, (s16)-1) >> 1)), 10, label);
    }
    y = pp_text_line_height() * 2 + 10;
    nat_text_lock_take();
    pp_text_font_set(11);
    nat_text_lock_give();
    visible = 0;
    for (index = 0; index < 14; index++) {
        if (!NAT_AT(options_menu_rows, index).enabled || index < options_menu_80149B84.scroll || visible >= options_menu_80149B84.visible_rows)
            continue;
        switch (index) {
        case 1:
            pp_options_row_draw(1, 160, y, (const char *)nat_str_entry(lang_text.strs, 13 * 4u), value_text(options.player_arrows));
            break;
        case 2:
            pp_options_row_draw(2, 160, y, (const char *)nat_str_entry(lang_text.strs, 15 * 4u), value_text(options.value));
            break;
        case 3:
            pp_options_row_draw(3, 160, y, (const char *)nat_str_entry(lang_text.strs, 16 * 4u), value_text(options.radar_on));
            break;
        case 4:
            pp_options_row_draw(4, 160, y, (const char *)nat_str_entry(lang_text.strs, 17 * 4u), value_text(options.clock_on));
            break;
        case 5:
            pp_options_row_draw(5, 160, y, (const char *)nat_str_entry(lang_text.strs, 18 * 4u), value_text(options.countdown_clock_on));
            break;
        case 6:
            pp_options_row_draw(6, 160, y, (const char *)nat_str_entry(lang_text.strs, 19 * 4u), value_text(options.tach_on));
            break;
        case 7:
            pp_options_row_draw(7, 160, y, (const char *)nat_str_entry(lang_text.strs, 20 * 4u), value_text(options.speedo_on));
            break;
        case 8:
            pp_options_row_draw(8, 160, y, (const char *)nat_str_entry(lang_text.strs, 21 * 4u), value_text(options.odometer_on));
            break;
        case 9:
            pp_options_row_draw(9, 160, y, (const char *)nat_str_entry(lang_text.strs, 22 * 4u), value_text(options.counters_on));
            break;
        case 10:
            pp_options_row_draw(10, 160, y, (const char *)nat_str_entry(lang_text.strs, 23 * 4u), value_text(options.shifter_on));
            break;
        case 11:
            pp_options_row_draw(11, 160, y, (const char *)nat_str_entry(lang_text.strs, 24 * 4u), value_text(options.metric));
            break;
        case 12:
            pp_options_row_draw(12, 160, y, (const char *)nat_str_entry(lang_text.strs, 26 * 4u), value_text(options.wrong_way_on));
            break;
        case 13:
            pp_options_row_draw(13, 160, y, (const char *)nat_str_entry(lang_text.strs, 14 * 4u), value_text(options.coin_display));
            break;
        case 0:
            pp_options_row_draw(0, 160, y, (const char *)nat_str_entry(lang_text.strs, 25 * 4u), (const char *)NAT_AT(language_names, nat_language_get()).text);
            break;
        }
        y = y + pp_text_line_height();
        visible++;
    }
    (screen_fade_set)(-1.0f);
    pp_text_shadow_set(text_801146BC.menu_shadow_a, text_801146BC.menu_shadow_b);
    pp_text_depth_set(-1.0f);
    return 1;
}

PPRet pp_thunk_options_screen_draw(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_options_screen_draw(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_options_screen_draw = { "options_screen_draw", 0x8010AEACu, "i", 'i', 32, pp_thunk_options_screen_draw, 'g' };

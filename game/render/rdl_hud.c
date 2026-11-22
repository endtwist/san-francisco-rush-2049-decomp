/*
 * rdl_hud — the race clock and the two varargs text routines of the 2D HUD.
 *
 * rdl_hud_race_clock draws the race time as "MM:SS.hh" in LCD style. It does
 * nothing unless the game state has bit 0x400000 set and bit 8 clear and the
 * clock option is on. The time (race_clock, seconds) is turned into
 * milliseconds and into the characters of the string; every digit is drawn
 * twice, first as an '8' in colour 0 (the unlit segments), then the real digit
 * in colour 1, while ':' and '.' are drawn once. The string is centred on the
 * per-screen position elapsed_bg_pos[screens - 1] and uses font 1 for one
 * player, font 2 otherwise. The hundredths digit is written to the buffer but
 * not drawn. It runs under the gfx lock queue (arr_801461C0[4]) only for the
 * font select.
 *
 * Native: the string and the digit buffer are local arrays; the callees are
 * the native text functions, called directly.
 *
 * The two variadic text routines (sprintf, printf) are in rdl_text_sprintf.c and
 * rdl_text_printf.c (native signatures with a typed argument array, rdl_text.h).
 *
 * ROM: 0x8010761C (1240 bytes)  rdl_hud_race_clock
 
 *
 * dc-direct: 0x800B41C0=frontend/text_spacing_set.c, 0x800B4200=frontend/text_font_set.c, 0x800B65B4=frontend/text_depth_set.c, 0x800B71D4=frontend/text_draw.c, 0x800B74A0=frontend/text_color_set.c, 0x800BDDFC=frontend/font_char_width.c
 */
#include "../runtime/pp_rt.h"
#include <string.h>
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "rom_calls.h"

#define GSTATE_DEMO 8u               /* gstate bit 3: the clock is not drawn */
#define GSTATE_CLOCK_VISIBLE 0x400000u
#define JUSTIFY_CENTRE 1
#define JUSTIFY_V_MIDDLE 3
#define COLOR_UNLIT 0
#define COLOR_LIT 1
#define CLOCK_CHARS 8                /* "MM:SS.hh": the hundredths digit is not drawn */

void pp_text_depth_set(f32 value);
s32 pp_text_font_set(s32 selection);
void pp_text_color_set(s32 mode);
void pp_text_draw(s16 x, s16 y, const u8 *object);
s32 pp_font_char_width(u16 id);
s8 pp_text_spacing_set(s8 value);
s32 rdl_hud_race_clock(u32 obj);

/* IDO's signed /2 (bgez / addiu 1 / sra 1) = C truncating division */
static inline s32 half_s(s32 v) { return v / 2; }

s32 rdl_hud_race_clock(u32 obj)
{
    u8 digits[CLOCK_CHARS + 1];      /* the time as characters; the ninth is written and never drawn */
    u8 glyph[2];                     /* one character as a string */
    s32 ms;
    s32 font;
    s32 width_digit;
    s32 width_colon;
    s32 x;
    s16 y;
    s8 spacing;
    u32 lock;
    u32 k;

    (void)obj;
    if (gstate & GSTATE_DEMO) return 1;
    if (!(gstate & GSTATE_CLOCK_VISIBLE)) return 1;
    if (clock_on == 0) return 1;

    ms = pp_f2i_s32(race_clock * 1000.0f);   /* mul.s, trunc.w.s */
    if (ms < 0) ms = 0;
    digits[0] = (u8)(ms / 600000 % 6 + '0');
    digits[1] = (u8)(ms / 60000 % 10 + '0');
    digits[2] = ':';
    digits[3] = (u8)(ms / 10000 % 6 + '0');
    digits[4] = (u8)(ms / 1000 % 10 + '0');
    digits[5] = '.';
    digits[6] = (u8)(ms / 100 % 10 + '0');
    digits[7] = (u8)(ms / 10 % 10 + '0');
    digits[8] = (u8)(ms % 10 + '0');

    pp_text_depth_set(0.0f);
    justify_v = JUSTIFY_V_MIDDLE;
    justify = JUSTIFY_CENTRE;
    font = nplayers == 1 ? 1 : 2;
    lock = nat_map_n64(&arr_801461C0[4]);
    rom_osRecvMesg(lock, 0, 1);
    pp_text_font_set(font);
    rom_osSendMesg(lock, 0, 0);

    width_digit = pp_font_char_width('8') + 1;
    spacing = pp_text_spacing_set(0);
    width_colon = pp_font_char_width(':') + 1;
    pp_text_spacing_set(spacing);

    y = (s16)NAT_AT(elapsed_bg_pos, nplayers - 1).y;
    x = elapsed_bg_pos[nplayers - 1].x - half_s(width_digit * 5 + width_colon * 2);
    glyph[1] = 0;
    for (k = 0; k < CLOCK_CHARS; k++) {
        u8 ch = digits[k];

        glyph[0] = ch;
        if (ch != ':' && ch != '.') {
            glyph[0] = '8';                  /* unlit LCD segment shadow */
            pp_text_color_set(COLOR_UNLIT);
            pp_text_draw((s16)x, y, glyph);
            glyph[0] = digits[k];
        }
        pp_text_color_set(COLOR_LIT);
        pp_text_draw((s16)x, y, glyph);
        if (k == 1 || k == 2 || k == 4 || k == 5) x += half_s(width_digit + width_colon);
        else x += width_digit;
    }
    justify_v = JUSTIFY_V_MIDDLE;
    justify = 0;
    pp_text_depth_set(-1.0f);
    return 1;
}

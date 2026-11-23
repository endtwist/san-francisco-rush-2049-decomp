/*
 * controller_missing_ticker — scrolls a message across the screen for the first player whose controller is not connected.
 *
 * Not a countdown. Each frame it scans the local players (one when game_mode is 2,
 * otherwise num_humans) for the first pad whose connected flag is 0 and stores that
 * index at 0x801613B0. If every pad is connected it parks the scroll position
 * (word 0x801146F8) at 320 and returns. Otherwise it builds a line from the
 * pointers at byte offsets 496, 500, 504, 508 and 512 of the lang_strs table, with
 * the player number (index + 1) and the player count, and draws it in font 11,
 * colour 22 at x = the scroll position. The line is at y = 8 when the game state has
 * bit 0x40000000, 4 or 8 set and at y = 205 otherwise, and is not drawn while game
 * state bit 1 or 2 is set. Each frame the position moves 1 pixel left; when the
 * line has scrolled fully off the left edge (text_width measures it) it wraps to 320.
 *
 * ROM: 0x800FBC30 (496 bytes)
 * Native: the pads are pads[] (PadState.connected), the language strings are entries of lang_text.strs (native/nat_str.h, byte offsets 496 .. 512), the scroll
 * position is controller_missing_x and the first pad without a controller first_missing_pad. The two buffers the original kept in its 264-byte frame (the number at
 * +0, 8 bytes; the line at +8, 256 bytes) are local arrays; the two format strings ("%d" and "%s%s%s%s%s%d%s") are string literals; the text functions are the
 * typed pp_text_* ones. The font lock is NAT_LOCK_FONT (platform state).
 *
 * dc-direct: 0x800B4360=render/rdl_text_sprintf.c, 0x800A4770=game/libc/strcat.c, 0x800B71D4=game/frontend/text_draw.c, 0x800B3FA4=game/frontend/text_width.c
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "native/nat_buf.h"
#include "native/nat_str.h"
#include "native/nat_lock_ids.h"
#include "frontend/fe10_pt_text.h"

u8 *pp_strcat(u8 *dest, const u8 *src);   /* libc/strcat.c */

void pp_controller_missing_ticker(void);

void pp_controller_missing_ticker(void)
{
    u8 number[8];
    u8 line[256];
    s32 n;
    s32 i;
    u32 state;
    s32 x;
    s32 w;

    n = game_mode == 2 ? 1 : (s32)num_humans;
    for (i = 0; i < n; i++) {
        if (NAT_AT(pads, i).connected == 0) {
            break;
        }
    }
    first_missing_pad = i;
    if (!(i < n)) {
        controller_missing_x = 320;
        return;
    }
    memset(number, 0, sizeof number);
    memset(line, 0, sizeof line);
    {
        RdlArg number_args[] = { RDL_I(i + 1), RDL_END };
        RdlArg line_args[] = { RDL_S(nat_str_entry(lang_text.strs, 496)), RDL_S(number), RDL_S(nat_str_entry(lang_text.strs, 500)), RDL_S(number),
                               RDL_S(nat_str_entry(lang_text.strs, 504)), RDL_I(n), RDL_S(nat_str_entry(lang_text.strs, 508)), RDL_END };

        pp_text_sprintf(number, (const u8 *)"%d", number_args);
        pp_text_sprintf(line, (const u8 *)"%s%s%s%s%s%d%s", line_args);
    }
    pp_strcat(line, nat_str_entry(lang_text.strs, 512));
    nat_lock_take(NAT_LOCK_FONT);
    pp_text_font_set(11);
    nat_lock_give(NAT_LOCK_FONT);
    pp_text_color_set(22);
    state = gstate;
    if (!(state & 1) && !(state & 2)) {
        if ((state & 1073741824) || (state & 4) || (state & 8)) {
            pp_text_draw((s16)controller_missing_x, 8, line);
        } else {
            pp_text_draw((s16)controller_missing_x, 205, line);
        }
    }
    x = controller_missing_x;
    w = pp_text_width(line, -1);
    controller_missing_x = x - 1;
    if (x - 1 < -w) {
        controller_missing_x = 320;
    }
}

PPRet pp_thunk_controller_missing_ticker(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_controller_missing_ticker();
    return r;
}
const PPPortInfo pp_info_controller_missing_ticker = { "controller_missing_ticker", 0x800FBC30u, "", 'v', 32, pp_thunk_controller_missing_ticker, 'g' };

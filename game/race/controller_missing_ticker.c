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
 * position is controller_missing_x and the first pad without a controller unk_801613B0. The two buffers the original kept in its 264-byte frame (the number at
 * +0, 8 bytes; the line at +8, 256 bytes) are local arrays that get the address of those frame slots (nat_frame_local) for the callees that still take
 * N64 addresses (sprintf, strcat, text_draw, text_width, and the two format strings, which are ROM data); the callees' writes into them land in the locals.
 * The font lock is the queue at 0x801461D0 (platform state).
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "native/nat_buf.h"
#include "native/nat_str.h"
#include "rom_calls.h"
#include "native/nat_lock_ids.h"

/* the converted callees, called directly */
void pp_text_color_set(s32 mode);
s32 pp_text_font_set(s32 selection);

void pp_controller_missing_ticker(void);

void pp_controller_missing_ticker(void)
{
    u8 number[8];
    u8 line[256];
    u32 number_addr;
    u32 line_addr;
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
    unk_801613B0 = i;
    if (!(i < n)) {
        controller_missing_x = 320;
        return;
    }
    memset(number, 0, sizeof number);
    memset(line, 0, sizeof line);
    number_addr = nat_frame_local(number, sizeof number, 264, 0);
    line_addr = nat_frame_local(line, sizeof line, 264, 8);
    rom_sprintf(number_addr, 0x80120308u, i + 1);
    (void)pp_call_i(0x80004990u, "iiiiiiiii", "sprintf", 9, pp_ai(line_addr), pp_ai(0x8012030Cu), pp_ai(nat_map_n64(nat_str_entry(lang_text.strs, 496))), pp_ai(number_addr),
                    pp_ai(nat_map_n64(nat_str_entry(lang_text.strs, 500))), pp_ai(number_addr), pp_ai(nat_map_n64(nat_str_entry(lang_text.strs, 504))), pp_ai((u32)n),
                    pp_ai(nat_map_n64(nat_str_entry(lang_text.strs, 508))));
    rom_strcat(line_addr, nat_map_n64(nat_str_entry(lang_text.strs, 512)));
    nat_lock_take(NAT_LOCK_FONT);
    pp_text_font_set(11);
    nat_lock_give(NAT_LOCK_FONT);
    pp_text_color_set(22);
    state = gstate;
    if (!(state & 1) && !(state & 2)) {
        if ((state & 1073741824) || (state & 4) || (state & 8)) {
            text_draw((s32)(s16)controller_missing_x, 8, line_addr);
        } else {
            text_draw((s32)(s16)controller_missing_x, 205, line_addr);
        }
    }
    x = controller_missing_x;
    w = text_width(line_addr, -1);
    controller_missing_x = x - 1;
    if (x - 1 < -w) {
        controller_missing_x = 320;
    }
    nat_local_release(number);
    nat_local_release(line);
}

PPRet pp_thunk_controller_missing_ticker(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_controller_missing_ticker();
    return r;
}
const PPPortInfo pp_info_controller_missing_ticker = { "controller_missing_ticker", 0x800FBC30u, "", 'v', 32, pp_thunk_controller_missing_ticker, 'g' };

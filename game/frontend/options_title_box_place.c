/*
 * options_title_box_place — places the title box of the options page.
 *
 * Selects font 13 under the text lock, builds the title text (the "CONTROLLER %d" string, with the current player's number, when 0x80116DA8 is set; otherwise string +0xC8) and measures it. It then moves the existing box
 * (0x80116DA4) with ui_box_move, or creates it with ui_box_create, centred at x 152 and y 6 and as wide as the text plus margins.
 *
 * ROM: 0x800DA174 (332 bytes)
 * Native: the 68-byte frame buffer is a local array (nat_frame_local); the strings are `const u8 *` of the language table (native/nat_str.h) passed on as addresses to the callees that still take
 * them; the box handle is options_menu.title_box.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_buf.h"
#include "native/nat_str.h"
#include "render/rdl_text.h"
#include "rom_calls.h"
arr_80116DE4_t * pp_ui_box_create(s32 x1, s32 y1, s32 x2, s32 y2, s32 style, s32 word40, s32 word44, s32 own);
s32 pp_text_width(const u8 *str, s16 maxlen);

s32 pp_text_font_set(s32 selection);
s16 pp_text_line_height(void);

void pp_options_title_box_place(void);
s32 pp_text_sprintf(u8 *dst, const u8 *fmt, const RdlArg *args);

void pp_options_title_box_place(void)
{
    u8 buf[0x44];
    u32 buf_addr;
    u32 w, v;
    s32 half;

    memset(buf, 0, sizeof buf);
    buf_addr = nat_frame_local(buf, sizeof buf, 0x48, 0);
    rom_osRecvMesg(nat_map_n64(&arr_801461C0[4]), 0, 1);
    pp_text_font_set(13);
    rom_osSendMesg(nat_map_n64(&arr_801461C0[4]), 0, 0);
    if (options_menu.controller_removed != 0) {
        const RdlArg args[] = { { 'i', { .i = (s32)((u32)unk_8015698C + 1u) } }, { 'p', { .p = nat_str_entry(lang_text.strs, 0x3A4) } }, { 0, { 0 } } };

        pp_text_sprintf(buf, fmt_options_box, args);
        w = (u32)text_width(buf_addr, -1);
    } else {
        w = (u32)pp_text_width(nat_str_entry(lang_text.strs, 0xC8), -1);
    }
    half = (s32)w / 2;
    if (options_menu.title_box != 0) {
        v = (u32)pp_text_line_height();
        ui_box_move(options_menu.title_box, (u32)(0x98 - half), 6, (u32)(half + 0xA8), v + 14);
    } else {
        v = (u32)pp_text_line_height();
        options_menu.title_box = (u32)nat_map_n64(pp_ui_box_create((u32)(0x98 - half), 6, (u32)(half + 0xA8), v + 14, 0xB0, 0, 0, 0));
    }
    nat_local_release(buf);
}

PPRet pp_thunk_options_title_box_place(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_options_title_box_place();
    return r;
}
const PPPortInfo pp_info_options_title_box_place = { "options_title_box_place", 0x800DA174u, "", 'v', 32, pp_thunk_options_title_box_place, 'o' };

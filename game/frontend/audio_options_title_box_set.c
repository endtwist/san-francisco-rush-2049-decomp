/*
 * audio_options_title_box_set — places the title box of the race-setup page.
 *
 * Same layout code as options_title_box_place, for the box at 0x80110648: selects font 13, measures the title (with the player number when 0x8011064C is clear, otherwise a string from the text table),
 * moves the box with ui_box_move or creates it with ui_box_create, centred at x 152.
 *
 * ROM: 0x800D67C0 (332 bytes)
 * Native: the frame buffer (80 bytes) is a local array (nat_frame_local); the strings are `const u8 *` of the language table (native/nat_str.h) passed on as addresses to the callees that still take them;
 * the box handle is audio_options.title_box; the lock word is arr_801461C0[4].
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_host.h"
#include "native/nat_buf.h"
#include "native/nat_str.h"
#include "render/rdl_text.h"
#include "rom_calls.h"
arr_80116DE4_t * pp_ui_box_create(s32 x1, s32 y1, s32 x2, s32 y2, s32 style, s32 word40, s32 word44, s32 own);
s32 pp_text_width(const u8 *str, s16 maxlen);

s32 pp_text_font_set(s32 selection);
s16 pp_text_line_height(void);

void pp_audio_options_title_box_set(void);
s32 pp_text_sprintf(u8 *dst, const u8 *fmt, const RdlArg *args);

void pp_audio_options_title_box_set(void)
{
    u8 buf[80];
    u32 buf_addr;
    u32 lock = nat_map_n64(&arr_801461C0[4]);
    s32 w;

    memset(buf, 0, sizeof buf);
    buf_addr = nat_frame_local(buf, sizeof buf, 80, 0);
    nat_text_lock_take();
    pp_text_font_set(13);
    nat_text_lock_give();
    if (audio_options.controller_flag) {
        const RdlArg args[] = { { 'i', { .i = (s32)(unk_8015698C + 1) } }, { 'p', { .p = nat_str_entry(lang_text.strs, 233 * 4u) } }, { 0, { 0 } } };

        pp_text_sprintf(buf, fmt_audio_box, args);
        w = text_width(buf_addr, -1);
    } else {
        w = pp_text_width(nat_str_entry(lang_text.strs, 52 * 4u), -1);
    }
    if (audio_options.title_box) {
        ui_box_move(audio_options.title_box, (u32)(152 - w / 2), 6, (u32)(w / 2 + 168), (u32)((s16)pp_text_line_height() + 14));
    } else {
        audio_options.title_box = (u32)nat_map_n64(pp_ui_box_create((u32)(152 - w / 2), 6, (u32)(w / 2 + 168), (u32)((s16)pp_text_line_height() + 14), 176, 0, 0, 0));
    }
    nat_local_release(buf);
}

PPRet pp_thunk_audio_options_title_box_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_audio_options_title_box_set();
    return r;
}
const PPPortInfo pp_info_audio_options_title_box_set = { "audio_options_title_box_set", 0x800D67C0u, "", 'v', 32, pp_thunk_audio_options_title_box_set, 'g' };

/*
 * video_options_title_box_set — creates or moves the top banner box (the name does not
 * match).
 *
 * Despite the name nothing loops. Under the lock 0x801461D0 it selects font 13
 * (text_font_set). It then measures a string: when the byte 0x8011AD6C is
 * nonzero, the text built by text_sprintf from the format at 0x80122614, the
 * number *0x8015698C + 1 and a field (+0x3A4) of the record pointed to by
 * 0x8017A4E4; otherwise the string at +0xD4 of that record. The box handle lives
 * at 0x8011AD68. The box is centred on x = 160, at y = 6, as wide as the text
 * plus 16 and as tall as the font line height plus 8: moved with ui_box_move if
 * the handle is set, created with ui_box_create otherwise. No text is drawn
 * here.
 *
 * ROM: 0x800B574C (332 bytes)
 * Native: the 76-byte frame buffer is a local array (nat_frame_local); the strings are `const u8 *` of the language table (native/nat_str.h) passed on as addresses to the
 * callees that still take them; the box handle is video_options.title_box. The format is the ROM string at 0x80122614, handed to the text sprintf callee as its address.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_buf.h"
#include "native/nat_str.h"
#include "rom_calls.h"

void pp_video_options_title_box_set(void);

void pp_video_options_title_box_set(void)
{
    u8 buf[0x4C];
    u32 buf_addr;
    u32 q = nat_map_n64(&arr_801461C0[4]);
    s32 half_w, w;
    u32 line;

    memset(buf, 0, sizeof buf);
    buf_addr = nat_frame_local(buf, sizeof buf, 0x90, 0x44);
    rom_osRecvMesg(q, 0, 1);
    text_font_set(13);
    rom_osSendMesg(q, 0, 0);
    if (video_options.controller_flag != 0) {
        pp_call_i(0x800B4360u, "iiii", "text_sprintf", 4, pp_ai(buf_addr), pp_ai(0x80122614u),
                  pp_ai((u32)unk_8015698C + 1u), pp_ai(nat_map_n64(nat_str_entry(lang_text.strs, 0x3A4))));
        w = text_width(buf_addr, -1);
    } else {
        w = text_width(nat_map_n64(nat_str_entry(lang_text.strs, 0xD4)), -1);
    }
    line = (u32)text_line_height();
    half_w = w / 2;
    if (video_options.title_box != 0) {
        ui_box_move((u32)video_options.title_box, (u32)(0x98 - half_w), 6, (u32)(half_w + 0xA8), line + 0xE);
    } else {
        video_options.title_box = (s32)ui_box_create((u32)(0x98 - half_w), 6, (u32)(half_w + 0xA8), line + 0xE, 0xB0, 0, 0, 0);
    }
    nat_local_release(buf);
}

PPRet pp_thunk_video_options_title_box_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_video_options_title_box_set();
    return r;
}
const PPPortInfo pp_info_video_options_title_box_set = { "video_options_title_box_set", 0x800B574Cu, "", 'v', 32, pp_thunk_video_options_title_box_set, 'o' };

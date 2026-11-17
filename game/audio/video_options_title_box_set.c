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
 */
#include "pp_rt.h"
#include "rom_calls.h"

void pp_video_options_title_box_set(void)
{
    PP_FRAME(fp, 0x90);
    const u32 q = 0x801461D0u, hslot = 0x8011AD68u, cfg = 0x8017A4E4u;
    s32 s0, v1;
    u32 v0;
    rom_osRecvMesg(q, 0, 1);
    text_font_set(13);
    rom_osSendMesg(q, 0, 0);
    if (pp_ld_s8(0x8011AD6Cu) != 0) {
        u32 buf = fp + 0x44;
        pp_call_i(0x800B4360u, "iiii", "text_sprintf", 4, pp_ai(buf), pp_ai(0x80122614u),
                  pp_ai(pp_ld_u32(0x8015698Cu) + 1), pp_ai(pp_ld_u32(pp_ld_u32(cfg) + 0x3A4)));
        s0 = text_width(buf, -1);
    } else {
        s0 = text_width(pp_ld_u32(pp_ld_u32(cfg) + 0xD4), -1);
    }
    v0 = text_line_height();
    v1 = s0 / 2;                                        /* sra with round-toward-zero fixup */
    if (pp_ld_u32(hslot) != 0) {
        pp_call_i(0x800B39BCu, "iiiii", "ui_box_move", 5, pp_ai(pp_ld_u32(hslot)),
                  pp_ai((u32)(0x98 - v1)), pp_ai(6), pp_ai((u32)(v1 + 0xA8)), pp_ai(v0 + 0xE));
    } else {
        u32 h = ui_box_create(0x98 - v1, 6, v1 + 0xA8, v0 + 0xE, 0xB0, 0, 0, 0);
        pp_st_u32(hslot, h);
    }
}

PPRet pp_thunk_video_options_title_box_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_video_options_title_box_set();
    return r;
}
const PPPortInfo pp_info_video_options_title_box_set = { "video_options_title_box_set", 0x800B574Cu, "", 'v', 32, pp_thunk_video_options_title_box_set, 'o' };

/*
 * audio_options_draw — draws the four-row race-setup options page.
 *
 * Task handler (the argument is the task record, passed on to audio_options_slide_draw in state 1; returns 1). The title is "CONTROLLER %d %s" in the pad-config mode (bit 0x7C0000 of 0x801174B4 and
 * 0x8011064C), otherwise string +0xD0, centred at y 10. Then four rows (selected row 0x80110638 in colour 0x16): the label right-aligned at x 0x8011065C - 5 and the value at +5, upper-cased: laps and opponents
 * ("%d" of 0x80146115 and 0x80146114), the setting named by 0x80110640 and the choice at 0x80146117. Ends with screen_fade_set(-1) and copies 0x801146BC / 0x801146C0 to 0x80118E28 / 0x80118E2C.
 *
 * ROM: 0x800FF298 (1164 bytes)
 */
#include "pp_rt.h"
#include "state.h"
#include "rom_calls.h"

#define LOCK()   (u32)rom_osRecvMesg(0x801461D0u, 0, 1)
#define UNLOCK() (u32)rom_osSendMesg(0x801461D0u, 0, 0)
#define SLOT(k)  (u32)text_font_set(k)
#define COLOR(c) text_color_set(c)
#define DRAW(x, y, s) text_draw((u32)(s32)(s16)(x), (u32)(s32)(s16)(y), s)
static u32 width(u32 s) { return text_width(s, -1); }
static u32 str(u32 off) { return pp_ld_u32(LD(g_lang_strs) + off); }
static u32 tbl(u32 idxoff) { return LD(menu_assets.strings) + pp_ld_u16(LD(menu_assets.header) + idxoff) * 4u; }
static s32 lineh(void) { return text_line_height(); }

s32 pp_audio_options_draw(u32 arg0)
{
    PP_FRAME(fp, 0x120);
    if (LD(audio_options.rows_built) == 1) {
        pp_call_v(0x800FEE04u, "i", "audio_options_slide_draw", 1, pp_ai(arg0));
        return 1;
    }
    text_depth_set(0.0f);
    LOCK(); SLOT(13); UNLOCK();
    COLOR(1);
    u32 buf = fp + 0xEC;
    if ((LD(g_gstate) & 0x7C0000u) && LD(audio_options.controller_flag) != 0) {
        pp_call_v(0x800B4360u, "iiii", "text_sprintf", 4, pp_ai(buf), pp_ai(0x8011F6C4u),
                  pp_ai(LD(p1_cur, 5, buttons) + 1), pp_ai(str(0x3A4)));
        DRAW(0xA0 - (width(buf) >> 1), 10, buf);
    } else {
        u32 w = width(str(0xD0));
        DRAW(0xA0 - (w >> 1), 10, str(0xD0));
    }
    s32 y = lineh() * 2 + 10;
    LOCK(); SLOT(10); UNLOCK();
    s32 cx = LD(audio_options.layout.value_x);
    pp_st_s32(fp + 0x118, cx);
    u32 s6 = 0x80146108u;
    for (s32 row = 0; row != 4; row++) {
        s32 xv = (s16)(cx + 5), xl = (s16)(cx - 5);
        COLOR(row == LD(audio_options.selected_row) ? 0x16 : 1);
        u32 w = width(pp_ld_u32(tbl(0x4E) + (u32)row * 4u));
        s32 yy = (s16)y;
        DRAW((u32)xl - w, yy, pp_ld_u32(tbl(0x4E) + (u32)row * 4u));
        switch (row) {
        case 0:
            pp_call_v(0x800B4360u, "iii", "text_sprintf", 3, pp_ai(buf), pp_ai(0x8011F6D8u), pp_ai((u32)(s32)pp_ld_s8(s6 + 0xD)));
            break;
        case 1:
            pp_call_v(0x800B4360u, "iii", "text_sprintf", 3, pp_ai(buf), pp_ai(0x8011F6DCu), pp_ai((u32)(s32)pp_ld_s8(s6 + 0xC)));
            break;
        case 2: {
            s32 v = LD(audio_options.song);
            u32 s;
            if (v == 12)      s = str(0x88);
            else if (v == 13) s = pp_ld_u32(tbl(0x20));
            else              s = pp_ld_u32(0x80110030u + (u32)v * 4u);
            text_strcpy(buf, s);
            break;
        }
        default: {
            s32 k = pp_ld_s8(s6 + 0xF);
            u32 s = pp_ld_u32(LD(menu_assets.strings) + (u32)k * 4u + pp_ld_u16(LD(menu_assets.header) + 0x50) * 4u);
            text_strcpy(buf, s);
            break;
        }
        }
        if (pp_ld_u8(buf) != 0) {
            for (u32 p = buf; ; p++) {
                u8 ch = pp_ld_u8(p);
                if (ch == 0)
                    break;
                pp_st_u8(p, ch >= 0x61 && ch < 0x7B ? (u8)(ch ^ 0x20) : ch);
            }
        }
        DRAW(xv, yy, buf);
        y += lineh();
    }
    screen_fade_set(-1.0f);
    u32 a = LD(g_text.menu_shadow_a), b = LD(g_text.menu_shadow_b);
    ST(g_text.shadow_color_a, a);
    ST(g_text.shadow_color_b, b);
    text_depth_set(-1.0f);
    return 1;
}

PPRet pp_thunk_audio_options_draw(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    r.i = (u32)pp_audio_options_draw(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_audio_options_draw = { "audio_options_draw", 0x800FF298u, "i", 'i', 32, pp_thunk_audio_options_draw, 'o' };

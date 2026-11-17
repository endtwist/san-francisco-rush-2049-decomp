/* OVERRIDE (hand decompilation) — wave2/loop.
 *   function : pause_confirm_draw   ROM addr 0x8010B9C8   size 700 bytes
 *   source   : written by hand from the ROM disassembly (tools/port2/loop/mdis2.py
 *              pause_confirm_draw); the only candidate did not parse.
 *   what     : blit callback (template 0x8011730C): visible while gstate 0x801170FC
 *              >= 7; draws a centred heading (text table 0x8017A4E4 +0x360) at
 *              (0x80117280, 0x80117282 + 2*line height) and below it a two-choice
 *              selector (string table entries lhu(*0x8017A4EC+0x30) and +1), the
 *              chosen one (0x80117354) in colour 1, the other in colour 0x16.
 *   IPA      : slot_state_setup (0x800B4200) takes its argument in $s2.
 * Bar: behavioural identity with the ROM (game/tests/oracle_loop/test.sh oracle). */
#include "pp_rt.h"

static void w2_lock_setup(s32 v)
{
    pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(0x801461D0u), pp_ai(0), pp_ai(1));
    pp_call_i(0x800B4200u, "i", "text_font_set", 1, pp_ai((u32)v));     /* IPA: $s2 */
    pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(0x801461D0u), pp_ai(0), pp_ai(0));
}
static u32 w2_width(u32 s) { return pp_call_i(0x800B3FA4u, "ii", "text_width", 2, pp_ai(s), pp_ai((u32)-1)); }
static s32 w2_lineh(void) { return (s32)pp_call_i(0x800B3F50u, "", "text_line_height", 0); }
static void w2_centred(s32 x, s32 y, u32 s)
{
    u32 w = w2_width(s);
    pp_call_v(0x800B71D4u, "iii", "text_draw", 3, pp_ai((u32)(s32)(s16)((s16)x - (s32)(w >> 1))),
              pp_ai((u32)(s32)(s16)y), pp_ai(s));
}
static void w2_colour(s32 c) { pp_call_v(0x800B74A0u, "i", "text_color_set", 1, pp_ai((u32)c)); }

s32 pp_pause_confirm_draw(u32 blt);

/* pause_confirm_draw @ 0x8010B9C8: hand decompiled (wave2/loop) */
s32 pp_pause_confirm_draw(u32 blt)
{
    PP_FRAME(_fp, 0x98);
    (void)_fp;
    s32 hv = pp_ld_s32(0x801170FCu) < 7;
    s32 hide = pp_ld_s8(blt + 0x1A);
    if (hv != hide) {
        pp_st_u8(blt + 0x1A, (u8)hv);
        pp_call_v(0x80094EC8u, "i", "UpdateBlit", 1, pp_ai(blt));
        hide = pp_ld_s8(blt + 0x1A);
    }
    if (hide != 0) return 1;
    pp_call_v(0x800B65B4u, "f", "text_depth_set", 1, pp_af(0.0f));
    w2_lock_setup(0xD);
    s32 x = pp_ld_s16(0x80117280u);
    s32 y = w2_lineh() * 2 + pp_ld_s16(0x80117282u);
    w2_lock_setup(0xA);
    w2_colour(1);
    w2_centred(x, y, pp_ld_u32(pp_ld_u32(0x8017A4E4u) + 0x360));
    y += w2_lineh();
    s32 w = (s32)w2_width(pp_ld_u32(pp_ld_u32(0x8017A4E4u) + 0x360));
    u32 tab = pp_ld_u32(0x8017A4F0u) + (u32)pp_ld_u16(pp_ld_u32(0x8017A4ECu) + 0x30) * 4;
    x = pp_ld_s16(0x80117280u) - w / 4;
    u32 s = pp_ld_u32(tab);
    w2_colour(pp_ld_s8(0x80117354u) ? 0x16 : 1);
    w2_centred(x, y, s);
    x = pp_ld_s16(0x80117280u) + w / 4;
    s = pp_ld_u32(pp_ld_u32(0x8017A4F0u) + (u32)pp_ld_u16(pp_ld_u32(0x8017A4ECu) + 0x30) * 4 + 4);
    w2_colour(pp_ld_s8(0x80117354u) ? 1 : 0x16);
    w2_centred(x, y, s);
    pp_call_v(0x800B65B4u, "f", "text_depth_set", 1, pp_af(-1.0f));
    return 1;
}

PPRet pp_thunk_pause_confirm_draw(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    r.i = (u32)pp_pause_confirm_draw(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_pause_confirm_draw = { "pause_confirm_draw", 0x8010B9C8u, "i", 'i', 32, pp_thunk_pause_confirm_draw, 'o' };

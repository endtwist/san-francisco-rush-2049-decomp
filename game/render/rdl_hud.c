/*
 * rdl_hud — the race clock and the two varargs text routines of the 2D HUD.
 *
 * rdl_hud_race_clock draws the race time as "MM:SS.hh" in LCD style. It does
 * nothing unless the game-state word 0x801174B4 has bit 0x400000 set and bit 8
 * clear and the clock option (0x8015723C) is on. The time (0x801543CC, seconds)
 * is turned into milliseconds and into the characters of the string; every
 * digit is drawn twice, first as an '8' in colour 0 (the unlit segments), then
 * the real digit in colour 1, while ':' and '.' are drawn once. The string is
 * centred on the per-screen position in the table at 0x80115C80 and uses font 1
 * for one player, font 2 otherwise. The hundredths digit is written to the
 * buffer but not drawn. It runs under the gfx lock queue 0x801461D0 only for
 * the font select.
 *
 * The two variadic text routines (sprintf 0x800B4360, printf 0x800BE9E8) are in rdl_text_sprintf.c and
 * rdl_text_printf.c (native signatures with a typed argument array, rdl_text.h).
 *
 * ROM: 0x8010761C (1240 bytes)  rdl_hud_race_clock
 */
#include "../runtime/pp_rt.h"
#include "rom_calls.h"
#include "state.h"

#define A_GSTATE     0x801174B4u   /* u32 game state bits                       */
#define A_CLOCK_ON   0x8015723Cu   /* s8  clock HUD option                      */
#define A_RACE_TIME  0x801543CCu   /* f32 race time, seconds                    */
#define A_JUSTIFY    0x80118E20u   /* s32 text justification h (1 = centre)     */
#define A_JUSTIFY_V  0x80118E24u   /* s32 text justification v                  */
#define A_NPLAYERS   0x80151AD0u   /* s16 screens                               */
#define A_CLOCK_POS  0x80115C80u   /* s32 {x, y}[screens], row n-1 at +8(n-1)   */
#define A_GFX_MQ     0x801461D0u   /* gfx lock message queue                    */

#define F_SET_DEPTH  0x800B65B4u
#define F_SET_FONT   0x800B4200u   /* IPA: font id in s2 */
#define F_CHAR_W     0x800BDDFCu
#define F_SPACING    0x800B41C0u
#define F_SET_COLOR  0x800B74A0u
#define F_DRAW_TEXT  0x800B71D4u

/* IDO's signed /2 (bgez / addiu 1 / sra 1) = C truncating division */
static inline s32 half_s(s32 v) { return v / 2; }

s32 rdl_hud_race_clock(u32 obj)
{
    (void)obj;   /* ROM spills a0 to the caller's home slot (sp+0xB8): dead store, not modelled on the packed caller frame */
    PP_FRAME_ROM(sp, 0xB8);
    u32 gs = LD(g_gstate);
    if (gs & 8u) return 1;
    if (!(gs & 0x400000u)) return 1;
    if (LD(clock_on) == 0) return 1;

    f32 t = pp_ld_f32(A_RACE_TIME) * 1000.0f;   /* mul.s */
    s32 ms = pp_f2i_s32(t);                 /* trunc.w.s */
    if (ms < 0) ms = 0;
    const u32 buf = sp + 0xA8u, str = sp + 0xA4u;
    pp_st_u8(buf + 0, (u8)(ms / 600000 % 6 + '0'));
    pp_st_u8(buf + 1, (u8)(ms / 60000 % 10 + '0'));
    pp_st_u8(buf + 2, ':');
    pp_st_u8(buf + 3, (u8)(ms / 10000 % 6 + '0'));
    pp_st_u8(buf + 4, (u8)(ms / 1000 % 10 + '0'));
    pp_st_u8(buf + 5, '.');
    pp_st_u8(buf + 6, (u8)(ms / 100 % 10 + '0'));
    pp_st_u8(buf + 7, (u8)(ms / 10 % 10 + '0'));
    pp_st_u8(buf + 8, (u8)(ms % 10 + '0'));      /* written, never drawn */

    text_depth_set(0.0f);
    pp_st_s32(A_JUSTIFY_V, 3);
    pp_st_s32(A_JUSTIFY, 1);
    s32 font = LD(g_nplayers) == 1 ? 1 : 2;
    rom_osRecvMesg(A_GFX_MQ, 0, 1);
    text_font_set(font);
    rom_osSendMesg(A_GFX_MQ, 0, 0);

    s32 w8 = font_char_width('8') + 1;
    s8 old = (s8)text_spacing_set(0);
    s32 wc = font_char_width(':') + 1;
    text_spacing_set((s32)old);

    u32 row = A_CLOCK_POS + 8u + (u32)(LD(g_nplayers) * 8);
    s16 y = (s16)pp_ld_s32(row - 4u);
    s32 x = pp_ld_s32(row - 8u) - half_s(w8 * 5 + wc * 2);
    pp_st_u8(str + 1, 0);
    for (u32 k = 0; k < 8; k++) {
        u8 ch = pp_ld_u8(buf + k);
        pp_st_u8(str, ch);
        if (ch != ':' && ch != '.') {
            pp_st_u8(str, '8');                  /* unlit LCD segment shadow */
            text_color_set(0);
            text_draw((s32)(s16)x, (s32)y, str);
            pp_st_u8(str, pp_ld_u8(buf + k));
        }
        text_color_set(1);
        text_draw((s32)(s16)x, (s32)y, str);
        if (k == 1 || k == 2 || k == 4 || k == 5) x += half_s(w8 + wc);
        else x += w8;
    }
    pp_st_s32(A_JUSTIFY_V, 3);
    pp_st_s32(A_JUSTIFY, 0);
    text_depth_set(-1.0f);
    return 1;
}

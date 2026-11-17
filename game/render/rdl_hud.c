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
 * rdl_sprintf_wrapper is sprintf(dst, fmt, ...) and rdl_text_printf is
 * printf(x, y, fmt, ...) into a 256-byte buffer followed by text_draw. Both
 * call vsprintf (0x80002CD0) with the extra arguments laid out in memory as the
 * ROM caller's argument slots, so "%d" and "%f" read the right values; the
 * number of slots is bounded from the format string. rdl_hud_vararg_ports lists
 * the two as installable ports.
 *
 * ROM: 0x8010761C (1240 bytes)  rdl_hud_race_clock
 * ROM: 0x800B4360 (size not recorded)  rdl_sprintf_wrapper
 * ROM: 0x800BE9E8 (size not recorded)  rdl_text_printf
 */
#include "../runtime/pp_rt.h"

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
    u32 gs = pp_ld_u32(A_GSTATE);
    if (gs & 8u) return 1;
    if (!(gs & 0x400000u)) return 1;
    if (pp_ld_s8(A_CLOCK_ON) == 0) return 1;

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

    pp_call_v(F_SET_DEPTH, "f", "text_depth_set", 1, pp_af(0.0f));
    pp_st_s32(A_JUSTIFY_V, 3);
    pp_st_s32(A_JUSTIFY, 1);
    s32 font = pp_ld_s16(A_NPLAYERS) == 1 ? 1 : 2;
    pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(A_GFX_MQ), pp_ai(0), pp_ai(1));
    pp_call_i(F_SET_FONT, "i", "text_font_set", 1, pp_ai((u32)font));
    pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(A_GFX_MQ), pp_ai(0), pp_ai(0));

    s32 w8 = (s32)pp_call_i(F_CHAR_W, "i", "font_char_width", 1, pp_ai('8')) + 1;
    s8 old = (s8)pp_call_i(F_SPACING, "i", "text_spacing_set", 1, pp_ai(0));
    s32 wc = (s32)pp_call_i(F_CHAR_W, "i", "font_char_width", 1, pp_ai(':')) + 1;
    pp_call_i(F_SPACING, "i", "text_spacing_set", 1, pp_ai((u32)(s32)old));

    u32 row = A_CLOCK_POS + 8u + (u32)(pp_ld_s16(A_NPLAYERS) * 8);
    s16 y = (s16)pp_ld_s32(row - 4u);
    s32 x = pp_ld_s32(row - 8u) - half_s(w8 * 5 + wc * 2);
    pp_st_u8(str + 1, 0);
    for (u32 k = 0; k < 8; k++) {
        u8 ch = pp_ld_u8(buf + k);
        pp_st_u8(str, ch);
        if (ch != ':' && ch != '.') {
            pp_st_u8(str, '8');                  /* unlit LCD segment shadow */
            pp_call_v(F_SET_COLOR, "i", "text_color_set", 1, pp_ai(0));
            pp_call_v(F_DRAW_TEXT, "iii", "text_draw", 3, pp_ai((u32)(s32)(s16)x), pp_ai((u32)(s32)y), pp_ai(str));
            pp_st_u8(str, pp_ld_u8(buf + k));
        }
        pp_call_v(F_SET_COLOR, "i", "text_color_set", 1, pp_ai(1));
        pp_call_v(F_DRAW_TEXT, "iii", "text_draw", 3, pp_ai((u32)(s32)(s16)x), pp_ai((u32)(s32)y), pp_ai(str));
        if (k == 1 || k == 2 || k == 4 || k == 5) x += half_s(w8 + wc);
        else x += w8;
    }
    pp_st_s32(A_JUSTIFY_V, 3);
    pp_st_s32(A_JUSTIFY, 0);
    pp_call_v(F_SET_DEPTH, "f", "text_depth_set", 1, pp_af(-1.0f));
    return 1;
}

/* 0x800B4360 sprintf wrapper: the ROM
 * spills a1..a3 to its caller's argument home slots and calls the BSD vsprintf
 * 0x80002CD0 (shim "fcvt") with ap = &a2 — so the varargs continue into the
 * caller's outgoing-argument area (a4.. at caller sp+0x10..):
 *     800B4368 sw a2,0x28(sp); sw a1,0x24(sp); sw a3,0x2C(sp)
 *     800B4374 jal 0x80002CD0 ; addiu a2,sp,0x28
 * Here the caller's PPArgs are laid out as the o32 slots the ROM would walk
 * (double/long 8-aligned, as the sprintf shim does). A port thunk is not told
 * how many args the caller passed, so the count is bounded from the format
 * string: every '%' and every '*' may consume one argument. That never
 * under-counts ("%%" is counted twice; extra slots are shadow-stack words
 * vsprintf does not read). The cap of 14 format slots keeps text_printf at 17
 * PPArgs, inside PP_MAXARGS (32). */
static int fmt_nargs(u32 fmt)
{
    int n = 0;
    for (u32 p = fmt;; p++) {
        u8 c = pp_ld_u8(p);
        if (!c) break;
        if (c == '%' || c == '*') n++;
    }
    return n < 14 ? n : 14;
}

/* lay a[first..] out as o32 argument slots starting at `base` (the slot of
 * a[first]); doubles/longs take an even slot pair counted from `align0` (the
 * absolute slot index of a[first]). `base` must be 4*align0 mod 8 so the pair
 * is 8-aligned in memory, where vsprintf's ap rounding looks for it. */
static void va_layout(const PPArg *a, int first, int n, u32 base, int align0)
{
    int slot = align0;
    for (int i = first; i < n && slot - align0 < 36; i++) {
        char k = a[i].k;
        if (k == 'd' || k == 'l') {
            u64 u;
            slot = (slot + 1) & ~1;
            if (k == 'd') memcpy(&u, &a[i].v.d, 8); else u = a[i].v.l;
            pp_st_u32(base + 4u * (u32)(slot - align0), (u32)(u >> 32));
            pp_st_u32(base + 4u * (u32)(slot - align0) + 4u, (u32)u);
            slot += 2;
        } else {
            u32 w;
            if (k == 'f') memcpy(&w, &a[i].v.f, 4); else w = a[i].v.i;
            pp_st_u32(base + 4u * (u32)(slot - align0), w);
            slot++;
        }
    }
}

s32 rdl_sprintf_wrapper(const PPArg *a)
{
    int n = 2 + fmt_nargs(a[1].v.i);
    PP_FRAME(fr, 8 * 20);     /* fr = slot 2 (a2): the ap the ROM passes (&a2 in the caller's home area) */
    va_layout(a, 2, n, fr, 2);
    return (s32)pp_call_i(0x80002CD0u, "iii", "vsprintf", 3, pp_ai(a[0].v.i), pp_ai(a[1].v.i), pp_ai(fr));
}

/* 0x800BE9E8 text printf:
 * (x, y, fmt, ...) -> vsprintf into a 256-byte buffer on its frame, then
 * draw_text 0x800B71D4((s16)x, (s16)y, buf). ROM:
 *     800BE9E8 addiu sp,-0x120; sw a0..a3 to the home slots 0x120..0x12C
 *     800BEA04 addiu a2,sp,0x12C (ap = &a3); jal 0x80002CD0; addiu a0,sp,0x20
 *     800BEA10 lh a0,0x122(sp); lh a1,0x126(sp); jal 0x800B71D4; addiu a2,sp,0x20 */
void rdl_text_printf(const PPArg *a)
{
    int n = 3 + fmt_nargs(a[2].v.i);
    PP_FRAME(fr, 0x100 + 8 * 21);   /* 256-byte buffer, then the vararg slots from a3 */
    /* slot k sits at caller sp + 4k with sp 8-aligned: slot 3 is 4 mod 8, so
     * the double after it (vsprintf rounds ap up to 8) lands in slots 4-5 */
    u32 buf = fr, va = fr + 0x104u;
    va_layout(a, 3, n, va, 3);
    pp_call_i(0x80002CD0u, "iii", "vsprintf", 3, pp_ai(buf), pp_ai(a[2].v.i), pp_ai(va));
    pp_call_v(0x800B71D4u, "iii", "text_draw", 3, pp_ai((u32)(s32)(s16)a[0].v.i), pp_ai((u32)(s32)(s16)a[1].v.i), pp_ai(buf));
}

/* ---- registration of the vararg ports ------------------------------------ */
static PPRet hr_sprintf(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    r.i = (u32)rdl_sprintf_wrapper(a);
    return r;
}
static PPRet hr_text_printf(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    rdl_text_printf(a);
    return r;
}
static const PPPortInfo hri_sprintf = { "text_sprintf", 0x800B4360u, "ii",  'v', 32, hr_sprintf,     'h' };
static const PPPortInfo hri_printf  = { "text_printf",     0x800BE9E8u, "iii", 'v', 32, hr_text_printf, 'h' };
static const PPPortInfo *const k_vararg_ports[] = { &hri_sprintf, &hri_printf, 0 };
const PPPortInfo *const *rdl_hud_vararg_ports(void) { return k_vararg_ports; }

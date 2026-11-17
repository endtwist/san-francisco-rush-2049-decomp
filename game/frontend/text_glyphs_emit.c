/*
 * text_glyphs_emit — emits the glyphs of a string into the display list.
 *
 * Sets the clip rectangle, the draw flags and the palette (ui_clip_rect_set, ui_draw_flags_set, ui_draw_flags_clear, ui_palette_set), looks the glyphs up in the font record (0x801497F0, glyph table 0x80149800) and draws each
 * one as a textured rectangle (draw_tex_rect).
 *
 * ROM: 0x800B6788 (1124 bytes)
 */
#include "pp_rt.h"

static void page_setup(u32 v0)
{
    u32 a3 = pp_ld_u16(v0 + 0x10), v1 = pp_ld_u16(v0 + 0x12);
    pp_call_v(0x80087A08u, "iiiiiiiiiii", "tex_image_load_emit", 11, pp_ai(pp_ld_u32(v0 + 0x18)),
              pp_ai(pp_ld_u16(0x80149B0Au)), pp_ai(pp_ld_u16(0x80149B2Au)), pp_ai(a3), pp_ai(v1),
              pp_ai(0), pp_ai(0), pp_ai(a3 - 1), pp_ai(v1 - 1), pp_ai(0), pp_ai(0));
}

/* IDO unsigned float->int under round-to-zero (cvt.w.s, Invalid -> retry biased by 2^31) */
static u32 f2u_rz(f32 f)
{
    if (f >= -2147483648.0f && f < 2147483648.0f) {      /* first cvt.w.s valid */
        s32 r = (s32)f;
        return r < 0 ? 0xFFFFFFFFu : (u32)r;
    }
    f32 g = f - 2147483648.0f;
    if (g >= -2147483648.0f && g < 2147483648.0f)
        return (u32)(s32)g | 0x80000000u;
    return 0xFFFFFFFFu;
}

/* hand decompiled, not mechanically ported (marker for the mutation pass, tools/port/mutgate_w2.py body()) */
void pp_text_glyphs_emit(u32 s0in, u32 s2in)
{
    u32 s0 = s0in & 0xFFFF, str = s2in, t2;
    s32 s2, s4, s1, v1, s3, step, wide, count;
    u32 s6 = 0;
    const u32 S1 = 0x80149B88u, S5 = 0x801497F0u, S7 = 0x80149B70u, FP = 0x80149800u;

    pp_call_v(0x800B3D18u, "i", "text_font_tables_refresh", 1, pp_ai(0));          /* t0 = 0 */
    pp_call_v(0x8008A3E4u, "iiii", "ui_clip_rect_set", 4, pp_ai(0), pp_ai(0),
              pp_ai(pp_ld_u32(0x8002AFC0u) - 1), pp_ai(pp_ld_u32(0x8002AFC4u) - 1));
    pp_call_v(0x800878E0u, "i", "ui_draw_flags_set", 1, pp_ai(pp_ld_u32(S1)));
    pp_call_v(0x8008705Cu, "i", "ui_draw_flags_clear", 1, pp_ai(~pp_ld_u32(S1)));
    pp_st_u32(0x8012E6D0u, 0);
    if (pp_ld_u32(S1) & 0x20)
        pp_st_u8(0x80149B4Bu, (u8)f2u_rz(pp_ld_f32(0x80114748u)));
    pp_call_v(0x8008A148u, "iiii", "ui_palette_set", 4, pp_ai(0x80149B48u), pp_ai(pp_ld_u32(0x80149B08u)),
              pp_ai(pp_ld_u32(0x80149B28u)), pp_ai(0));
    page_setup(pp_ld_u32(0x80149820u));
    s3 = 0;
    if (pp_ld_u8(str) == 0xFF) { s0 = (s0 - 2) & 0xFFFF; t2 = str + 1; wide = 1; step = 2; }
    else                       { s0 = (s0 - 1) & 0xFFFF; t2 = str;     wide = 0; step = 1; }
    s2 = pp_ld_s16(0x80149D92u);
    s4 = pp_ld_s16(0x80149D9Eu);
    v1 = -1;
    count = (s32)s0;
    if (count <= 0) return;
    do {
        u32 v0;
        if (wide) s1 = pp_ld_u8(t2 + s3) << 8 | pp_ld_u8(t2 + s3 + 1);
        else      s1 = pp_ld_u8(t2 + s3);
        if (s1 == 0x0A) {
            v0 = pp_ld_u32(S5);
            s2 = pp_ld_s16(0x80149D92u);
            s1 = -1;
            s4 = s4 + pp_ld_u8(v0 + 2) + pp_ld_u8(v0 + 3) + pp_ld_s8(0x80149B60u);
            goto next;
        }
        if (s1 == 0x20 || s1 >= 0x100) goto advance;
        s1 = pp_ld_s16(0x80149878u + (u32)s1 * 2);
        if (s1 < 0) goto advance;
        if (v1 > 0) {
            v0 = pp_ld_u32(S5);
            if (pp_ld_u8(v0 + 0xA) != 0 && pp_ld_u8(v0 + 9) == 0)
                s2 -= pp_ld_u8(pp_ld_u32(pp_ld_u32(FP) + (u32)s1 * 12) + (u32)v1);
        }
        {
            u32 g = pp_ld_u32(FP) + (u32)s1 * 12;
            u32 t0 = pp_ld_u8(g + 5), t1, gw;
            s32 off = 0, a0;
            if (s6 != t0) {
                s6 = t0;
                page_setup(pp_ld_u32(0x80149820u + t0 * 4));
            }
            v0 = pp_ld_u32(S5);
            t1 = pp_ld_u8(g + 8);
            gw = pp_ld_u8(g + 6);
            if (pp_ld_u8(v0 + 9) != 0)
                off = (pp_ld_u8(v0 + 6) - (s32)t1 + (s32)gw - 1) / 2;
            a0 = off + s2;
            {
                u32 t7 = pp_ld_u8(g + 9), gh = pp_ld_u8(g + 7);
                pp_call_v(0x80087110u, "iiiiii", "draw_tex_rect", 6, pp_ai((u32)a0), pp_ai((u32)s4),
                          pp_ai(t1 + a0 - gw), pp_ai(t7 + s4 - gh), pp_ai(gw), pp_ai(gh));
            }
            v0 = pp_ld_u32(S5);
            {
                s32 adv = pp_ld_u8(v0 + 9) != 0 ? (s32)pp_ld_u8(v0 + 6)
                                                : pp_ld_u8(g + 8) - pp_ld_u8(g + 6) + 1;
                s2 = s2 + adv + pp_ld_s8(S7);
            }
            goto next;
        }
    advance:
        v0 = pp_ld_u32(S5);
        s1 = -1;
        if (pp_ld_u8(v0 + 9) == 0) s2 += pp_ld_u8(v0 + 7);
        else                       s2 += pp_ld_u8(v0 + 6) + pp_ld_s8(S7);
    next:
        v1 = s1;
        s3 += step;
    } while (s3 < count);
}

PPRet pp_thunk_text_glyphs_emit(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    pp_text_glyphs_emit(a[1].v.i /* s0 length */, a[0].v.i /* s2 string */);
    return r;
}
const PPPortInfo pp_info_text_glyphs_emit = { "text_glyphs_emit", 0x800B6788u, "ii", 'v', 32, pp_thunk_text_glyphs_emit, 'o' };

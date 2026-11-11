/* gamecore/frontend/fe10_video.c — main image: the VIDEO menu screen's custom
 * draw 0x8010F218 (front-end state 0x1000) and its static 0x8010EA08,
 * hand-ported 1:1 from the ROM disassembly (tools/playable/mdis.py 0x8010F218
 * fn --dump dumps/load10/emu/menu.bin.gz), lane fedraw (docs/076 sec. 11).
 * Every ROM store and call is kept, in ROM order; every value is read from
 * the mirror (no ROM data compiled in). Registered (origin 'h') through
 * gamecore/ported/hand/fe10_adapters.c.
 *
 * 0x8010F218 is a blit "info" callback: its address sits in the screen's
 * blit records (0x8011ACE0 / 0x8011AD28, texname -1: sound_control 0x800B37E8
 * puts it in Blit.Info); the blit draw calls it with a0 = the blit and keeps
 * the int it returns. a0 is only saved in the caller's home slot (sp+0x1C8);
 * the function returns 1 on both paths. Frame 0x1C8 (saves s0..s7, fp, ra,
 * f20..f30).
 *
 * Behaviour (ROM order), DL = the gfx pointer word 0x80149438 (each command:
 * pointer += 8, then the two words):
 *   E7000000 0 (pipe sync), FCFFFFFF FFFDF6FB (combine), EE000000 00100000,
 *   FA000000 FFFFFFFF, F6080280 00060230; then 32 grey bars, 8 px wide, x
 *   from 0x20 (four per pass, grey levels 0 / 8 / 16 / 24 + 0x20 per pass,
 *   until the fourth level reaches 0x118): FA000000 (g<<24|g<<16|g<<8|0xFF),
 *   F6000000|((x+8)&0x3FF)<<14|0x280, ((x)&0x3FF)<<14|0x230; a black bar at
 *   the end (0x000000FF); white/black rectangles rows 0x280..0x2D0..0x320 at x
 *   0x38..0x68; red (FF0000FF) 0x38..0x68, then white/black 0x68..0x88, green
 *   (00FF00FF) 0x88..0xB8, white/black 0xB8..0xD8, blue (0000FFFF)
 *   0xD8..0x108, white/black 0x108..0x128; E7000000 0.
 *   s32 0x8011AC94 == 1: 0x8010EA08 () and return 1. Else:
 *   0x800B65B4 (0.0f); osRecvMesg (0x801461D0, 0, 1); 0x800B4200 (font 0xD, in s2);
 *   osSendMesg (0x801461D0, 0, 0); 0x800B74A0 (1); with a game-state bit of
 *   0x7C0000 in 0x801174B4 and s8 0x8011AD6C != 0: sprintf (buf sp+0x18C,
 *   0x80122628, s32 0x8015698C + 1, *(*0x8017A4E4 + 0x3A4)) and that buffer
 *   centred at y 10 (0x800B3FA4 width, 0x800B71D4 (0xA0 - w/2, 10, buf)),
 *   else the string *(*0x8017A4E4 + 0xD4) the same way; row height s6 =
 *   0x800B3F50 () * 2 + 10; again the recv / 0x800B4200 (0xB) / send; then for
 *   the four players k with s8 0x8011AD40 [k] != 0: 0x800B74A0 (k == s32
 *   0x8011AD44 ? 0x16 : 1), the name string *(*0x8017A4F0 + 4 * (u16
 *   *(*0x8017A4EC + 0x52)) + 4 k) right-aligned at x s32 0x8011AD7C - 5, y
 *   s6; players 0 / 1 also a value line: sprintf (buf, 0x8012263C /
 *   0x8012264C, s32 0x8011AD4C / 0x8011AD50 > 0 ? 0x80122644 / 0x80122654 :
 *   0x80122648 / 0x80122658, the value) at x 0x8011AD7C + 5; s6 +=
 *   0x800B3F50 (). Then 0x800ED66C (-1.0f); the words 0x801146BC / 0x801146C0
 *   copied to 0x80118E28 / 0x80118E2C; 0x800B65B4 (-1.0f).
 *
 * 0x8010EA08 (frame 0x138, saves only ra; it uses the caller's s / f
 * registers unsaved) — the per-player screen-adjust view:
 *   s16 0x801569B0 = s16 0x80156988 = 0xA0; 0x800B65B4 (0.0f); 0x80118E24 =
 *   1, 0x80118E20 = 0; recv / 0x800B4200 (0xD) / send; 0x800B74A0 (1); the title
 *   *(*0x8017A4E4 + 0xD4) at the screen position of 0x8011AC84 (0x800A6244
 *   (0, 0x8011AC84, 0x80150B70, 0, out sp+0xF8)) centred; recv / setup (0xB) / send;
 *   for each player k (s8 0x8011AD40 [k] != 0) with the f32 x of its
 *   0x40-byte record 0x8011A994 + 64 k (+8) not in (f32 0x801249E0, f32
 *   0x801249DC): 0x800ED66C (128.0f inside (0x801249D8, 0x801249D4), else
 *   -1.0f), the colour words as above and 0x800B74A0 (x < f32 0x801249E4 ? 1
 *   : 0x16); the name at the position of record +0x30 (x - 0x37); players 0 /
 *   1 the value line (formats 0x8012265C / 0x8012266C, 0x80122664 / 68,
 *   0x80122674 / 78) at record +0x130 (x - 0x23). Then 0x80118E20 = 1,
 *   0x80118E24 = 3, 0x800ED66C (-1.0f), the colour words, 0x800B65B4 (-1.0f).
 *   Two box widgets, s8 0x8011AD54 / 0x8011AD58 == 1 (else their handle
 *   s32 0x8011AD60 / 0x8011AD64 is released, 0x800DC720, and cleared): recv
 *   / setup (0xA) / send; handle 0 -> created: 0x800BDEBC (s16 0x80156988 /
 *   0x801569B0, *(*0x8017A4E4 + 0x364 / 0x368)) (+1 for the second) x
 *   0x800B3F50 () -> s16 0x8011AD80 / 0x8011AD84, 0x800B3B4C (0x98 - h/2,
 *   0x33, h/2 + 0xA8, t + 0x3B, 0xB0, 0, 0, 0) -> handle; 0x800BE078 (0xA0,
 *   0x37, h, t, -1, 0, *(..)); the second also its two arrows: 0x800B74A0 (s8
 *   0x8011AD5C ? 0x16 : 1) and the string *(*0x8017A4F0 + 4 * u16
 *   *(*0x8017A4EC + 0x30)) at (0xA0 - h/4, t - 0x800B3F50 () + 0x37), then
 *   0x800B74A0 (s8 0x8011AD5C ? 1 : 0x16) and the next string at (h/4 + 0xA0,
 *   same y). Last: 0x80118E20 = 0, 0x80118E24 = 3.
 *
 * fe10-mutate targets: video,videoadj ; funcs: dl,bar,rect,mesg_setup,centred,fe_video_draw,colour_words,player_value,fe_video_adjust,box */
#include "ported/rt/pp_rt.h"
#include <string.h>

#define CI(addr, sig, lbl, n, ...) pp_call_i(addr, sig, lbl, n, ##__VA_ARGS__)
#define CV(addr, sig, lbl, n, ...) pp_call_v(addr, sig, lbl, n, ##__VA_ARGS__)
#define A pp_ai

#define DLP      0x80149438u
#define MESGQ    0x801461D0u
#define GAME     0x8017A4E0u

/* one 8-byte display-list command: pointer += 8, then w1 / w0 */
static void dl(u32 w0, u32 w1)
{
    u32 p = pp_ld_u32(DLP);
    pp_st_u32(DLP, p + 8);
    pp_st_u32(p + 4, w1);
    pp_st_u32(p, w0);
}

/* FA prim colour, grey level g (byte) */
static void bar(u32 g)
{
    g &= 0xFF;
    dl(0xFA000000u, g << 24 | g << 16 | g << 8 | 0xFF);
}

/* F6 fill rectangle: x0 / x1 in bits 14.., y in the low bits */
static void rect(u32 x1, u32 y1, u32 x0, u32 y0)
{
    dl(((x1 & 0x3FF) << 14) | 0xF6000000u | y1, ((x0 & 0x3FF) << 14) | y0);
}

/* the font selection 0x800B4200 (its argument in s2, set in the ROM's delay
 * slot) inside the lock osRecvMesg / osSendMesg on 0x801461D0 */
static u32 mesg_setup(u32 font)
{
    CI(0x80007270u, "iii", "osRecvMesg", 3, A(MESGQ), A(0), A(1));
    u32 v = CI(0x800B4200u, "i", "slot_state_setup", 1, A(font));
    CI(0x800075E0u, "iii", "osSendMesg", 3, A(MESGQ), A(0), A(0));
    return v;
}

/* the string s centred on x 0xA0 at y 10 */
static void centred(u32 s)
{
    u32 w = CI(0x800B3FA4u, "ii", "object_manager_update", 2, A(s), A(0xFFFFFFFFu));
    CV(0x800B71D4u, "iii", "state_utility", 3, A((u32)(s32)(s16)(0xA0u - (w >> 1))), A(10), A(s));
}

/* the two colour words 0x801146BC / 0x801146C0 -> 0x80118E28 / 0x80118E2C, the
 * first through the local word at fp + lo, the second kept at fp + lo + 4 */
static void colour_words(u32 fp, u32 lo)
{
    pp_st_u32(fp + lo, pp_ld_u32(0x801146BCu));
    u32 a = pp_ld_u32(fp + lo);
    u32 b = pp_ld_u32(0x801146C0u);
    pp_st_u32(0x80118E28u, a);
    pp_st_u32(0x80118E2Cu, b);
    pp_st_u32(fp + lo + 4, b);
}

/* players 0 / 1: the value line sprintf (buf, fmt, val > 0 ? pos : neg, val) at (x, y) */
static void player_value(u32 buf, u32 fmt, u32 pos, u32 neg, u32 val_addr, u32 x, u32 y)
{
    s32 v = pp_ld_s32(val_addr);
    u32 a2 = v > 0 ? pos : neg;
    CV(0x800B4360u, "iiii", "sprintf", 4, A(buf), A(fmt), A(a2), A((u32)v));
    CV(0x800B71D4u, "iii", "state_utility", 3, A((u32)(s32)(s16)x), A((u32)(s32)(s16)y), A(buf));
}

/* one box widget of 0x8010EA08 (k 0: 0x8011AD54 / 0x8011AD60 / 0x8011AD80 /
 * 0x80156988 / +0x364; k 1: 0x8011AD58 / 0x8011AD64 / 0x8011AD84 / 0x801569B0 /
 * +0x368 and the two arrows) */
static void box(u32 fp, int k)
{
    u32 on = k ? 0x8011AD58u : 0x8011AD54u, hnd = k ? 0x8011AD64u : 0x8011AD60u;
    u32 hv = k ? 0x8011AD84u : 0x8011AD80u, hh = k ? 0x801569B0u : 0x80156988u;
    u32 off = k ? 0x368u : 0x364u;
    if (pp_ld_s8(on) != 1) {
        u32 a0 = pp_ld_u32(hnd);
        if (a0 != 0) {
            CV(0x800DC720u, "i", "sound_handles_array_clear", 1, A(a0));
            pp_st_u32(hnd, 0);
        }
        return;
    }
    mesg_setup(0xA);
    if (pp_ld_u32(hnd) == 0) {
        u32 v = CI(0x800BDEBCu, "ii", "camera_zoom_fov", 2, A((u32)(s32)pp_ld_s16(hh)),
                   A(pp_ld_u32(pp_ld_u32(0x8017A4E4u) + off)));
        s32 s0 = (s16)(k ? v + 1 : v);
        u32 n = CI(0x800B3F50u, "", "object_bytes_sum_global", 0);
        s32 h = pp_ld_s16(hh);
        pp_st_u32(fp + 0x14, 0);
        pp_st_u32(fp + 0x18, 0);
        pp_st_u32(fp + 0x1C, 0);
        s32 t0 = (s16)(n * (u32)s0);
        s32 half = h / 2;
        pp_st_u32(fp + 0x10, 0xB0);
        pp_st_s16(hv, (s16)t0);
        pp_st_u32(hnd, CI(0x800B3B4Cu, "iiiiiiii", "ambient_sound_set", 8, A((u32)(0x98 - half)), A(0x33),
                          A((u32)(half + 0xA8)), A((u32)(t0 + 0x3B)), A(0xB0), A(0), A(0), A(0)));
    }
    s32 t0 = pp_ld_s16(hv);
    u32 g = pp_ld_u32(0x8017A4E4u);
    pp_st_u32(fp + 0x10, 0xFFFFFFFFu);
    pp_st_u32(fp + 0x14, 0);
    u32 w = pp_ld_u32(g + off);
    pp_st_u32(fp + 0x18, w);
    CV(0x800BE078u, "iiiiiii", "camera_auto_follow", 7, A(0xA0), A(0x37), A((u32)(s32)pp_ld_s16(hh)), A((u32)t0),
       A(0xFFFFFFFFu), A(0), A(w));
    if (!k) return;
    u32 n = CI(0x800B3F50u, "", "object_bytes_sum_global", 0);
    s32 h = pp_ld_s16(0x801569B0u);
    t0 = pp_ld_s16(0x8011AD84u);
    u32 tab = pp_ld_u32(GAME + 0x10);
    s32 y = t0 - (s32)n + 0x37;
    s32 x = 0xA0 - h / 4;
    u32 s3 = pp_ld_u32(tab + 4u * pp_ld_u16(pp_ld_u32(GAME + 0xC) + 0x30));
    u32 a2 = pp_ld_s8(0x8011AD5Cu) != 0 ? 0x16u : 1u;
    CV(0x800B74A0u, "i", "dispatch_handler", 1, A(a2));
    s32 s2 = (s16)y;
    CV(0x800B71D4u, "iii", "state_utility", 3, A((u32)(s32)(s16)x), A((u32)s2), A(s3));
    h = pp_ld_s16(0x801569B0u);
    u32 ix = pp_ld_u16(pp_ld_u32(GAME + 0xC) + 0x30);
    x = h / 4 + 0xA0;
    s3 = pp_ld_u32(pp_ld_u32(GAME + 0x10) + 4u * ix + 4);
    a2 = pp_ld_s8(0x8011AD5Cu) != 0 ? 1u : 0x16u;
    CV(0x800B74A0u, "i", "dispatch_handler", 1, A(a2));
    CV(0x800B71D4u, "iii", "state_utility", 3, A((u32)(s32)(s16)x), A((u32)s2), A(s3));
}

/* 0x8010EA08: the screen-adjust view (frame 0x138) */
void fe_video_adjust(void)
{
    pp_st_s16(0x801569B0u, 0xA0);
    PP_FRAME_ROM(fp, 0x138);
    pp_st_s16(0x80156988u, 0xA0);
    CV(0x800B65B4u, "f", "render_helper", 1, pp_af(0.0f));
    pp_st_u32(0x80118E24u, 1);
    pp_st_u32(0x80118E20u, 0);
    mesg_setup(0xD);
    CV(0x800B74A0u, "i", "dispatch_handler", 1, A(1));
    pp_st_u32(fp + 0x10, fp + 0xF8);
    CV(0x800A6244u, "iiiii", "func_800A6244", 5, A(0), A(0x8011AC84u), A(0x80150B70u), A(0), A(fp + 0xF8));
    u32 g = pp_ld_u32(0x8017A4E4u);
    s32 s1 = pp_ld_s16(fp + 0xF8), s0 = pp_ld_s16(fp + 0xFA);
    u32 s3 = pp_ld_u32(g + 0xD4);
    u32 w = CI(0x800B3FA4u, "ii", "object_manager_update", 2, A(s3), A(0xFFFFFFFFu));
    CV(0x800B71D4u, "iii", "state_utility", 3, A((u32)(s32)(s16)((u32)s1 - (w >> 1))), A((u32)(s32)(s16)s0), A(s3));
    mesg_setup(0xB);
    f32 f28 = pp_ld_f32(0x801249D4u), f26 = pp_ld_f32(0x801249D8u);
    f32 f24 = pp_ld_f32(0x801249DCu), f22 = pp_ld_f32(0x801249E0u);
    u32 buf = fp + 0xFC;
    for (u32 k = 0; k != 4; k++) {
        if (pp_ld_s8(0x8011AD40u + k) == 0) continue;
        u32 rec = 0x8011A994u + (k << 6);
        f32 x = pp_ld_f32(rec + 8);
        if (f22 < x && x < f24) continue;
        if (f26 < x && x < f28)
            CV(0x800ED66Cu, "f", "func_800ED66C", 1, pp_af(128.0f));
        else
            CV(0x800ED66Cu, "f", "func_800ED66C", 1, pp_af(-1.0f));
        if (pp_ld_f32(rec + 8) < pp_ld_f32(0x801249E4u)) {
            colour_words(fp, 0x90);
            CV(0x800B74A0u, "i", "dispatch_handler", 1, A(1));
        } else {
            colour_words(fp, 0x88);
            CV(0x800B74A0u, "i", "dispatch_handler", 1, A(0x16));
        }
        pp_st_u32(fp + 0x10, fp + 0xF8);
        CV(0x800A6244u, "iiiii", "func_800A6244", 5, A(0), A(rec + 0x30), A(0x80150B70u), A(0), A(fp + 0xF8));
        u32 nm = pp_ld_u32(pp_ld_u32(GAME + 0x10) + 4u * pp_ld_u16(pp_ld_u32(GAME + 0xC) + 0x52) + 4 * k);
        s1 = pp_ld_s16(fp + 0xF8) - 0x37;
        s0 = pp_ld_s16(fp + 0xFA);
        CV(0x800B71D4u, "iii", "state_utility", 3, A((u32)(s32)(s16)s1), A((u32)(s32)(s16)s0), A(nm));
        pp_st_u32(fp + 0x10, fp + 0xF8);
        CV(0x800A6244u, "iiiii", "func_800A6244", 5, A(0), A(rec + 0x130), A(0x80150B70u), A(0), A(fp + 0xF8));
        s1 = pp_ld_s16(fp + 0xF8) - 0x23;
        s0 = pp_ld_s16(fp + 0xFA);
        if (k == 0)
            player_value(buf, 0x8012265Cu, 0x80122664u, 0x80122668u, 0x8011AD4Cu, (u32)s1, (u32)s0);
        else if (k == 1)
            player_value(buf, 0x8012266Cu, 0x80122674u, 0x80122678u, 0x8011AD50u, (u32)s1, (u32)s0);
    }
    pp_st_u32(0x80118E20u, 1);
    pp_st_u32(0x80118E24u, 3);
    CV(0x800ED66Cu, "f", "func_800ED66C", 1, pp_af(-1.0f));
    colour_words(fp, 0x78);
    CV(0x800B65B4u, "f", "render_helper", 1, pp_af(-1.0f));
    box(fp, 0);
    box(fp, 1);
    pp_st_u32(0x80118E20u, 0);
    pp_st_u32(0x80118E24u, 3);
}

/* 0x8010F218: the VIDEO screen's blit draw (a0 = the blit, saved only) */
s32 fe_video_draw(u32 a0)
{
    PP_FRAME_ROM(fp, 0x1C8);
    pp_st_u32(fp + 0x1C8, a0);
    dl(0xE7000000u, 0);
    dl(0xFCFFFFFFu, 0xFFFDF6FBu);
    dl(0xEE000000u, 0x00100000u);
    dl(0xFA000000u, 0xFFFFFFFFu);
    dl(0xF6080280u, 0x00060230u);
    /* the grey ramp: four bars per pass */
    u32 x = 0x20, s0 = 0, s1 = 8, s2 = 0x10, t4 = 0x18;
    do {
        bar(s0); rect(x + 8, 0x280, x, 0x230); x += 8;
        bar(s1); rect(x + 8, 0x280, x, 0x230); x += 8;
        bar(s2); rect(x + 8, 0x280, x, 0x230); x += 8;
        bar(t4); rect(x + 8, 0x280, x, 0x230); x += 8;
        t4 += 0x20; s2 += 0x20; s1 += 0x20; s0 += 0x20;
    } while (t4 != 0x118);
    dl(0xFA000000u, 0xFF);
    rect(x + 8, 0x280, x, 0x230);
    /* the colour patches */
    dl(0xFA000000u, 0xFFFFFFFFu);
    dl(0xF60E02D0u, 0x00060280u);
    dl(0xFA000000u, 0xFF);
    dl(0xF60E0320u, 0x000602D0u);
    dl(0xFA000000u, 0xFF0000FFu);
    u32 p = 0x68;
    rect(p, 0x320, 0x38, 0x280);
    u32 q = p + 0x20;
    dl(0xFA000000u, 0xFFFFFFFFu);
    rect(q, 0x2D0, p, 0x280);
    dl(0xFA000000u, 0xFF);
    rect(q, 0x320, p, 0x2D0);
    p = q + 0x30;
    dl(0xFA000000u, 0x00FF00FFu);
    rect(p, 0x320, q, 0x280);
    q = p + 0x20;
    dl(0xFA000000u, 0xFFFFFFFFu);
    rect(q, 0x2D0, p, 0x280);
    dl(0xFA000000u, 0xFF);
    rect(q, 0x320, p, 0x2D0);
    p = q + 0x30;
    dl(0xFA000000u, 0x0000FFFFu);
    rect(p, 0x320, q, 0x280);
    q = p + 0x20;
    dl(0xFA000000u, 0xFFFFFFFFu);
    rect(q, 0x2D0, p, 0x280);
    dl(0xFA000000u, 0xFF);
    rect(q, 0x320, p, 0x2D0);
    dl(0xE7000000u, 0);
    if (pp_ld_s32(0x8011AC94u) == 1) {
        fe_video_adjust();
        return 1;
    }
    CV(0x800B65B4u, "f", "render_helper", 1, pp_af(0.0f));
    mesg_setup(0xD);
    CV(0x800B74A0u, "i", "dispatch_handler", 1, A(1));
    u32 buf = fp + 0x18C;
    if ((pp_ld_u32(0x801174B4u) & 0x7C0000u) && pp_ld_s8(0x8011AD6Cu) != 0) {
        u32 a2 = pp_ld_u32(0x8015698Cu) + 1;
        CV(0x800B4360u, "iiii", "sprintf", 4, A(buf), A(0x80122628u), A(a2), A(pp_ld_u32(pp_ld_u32(GAME + 4) + 0x3A4)));
        centred(buf);
    } else {
        centred(pp_ld_u32(pp_ld_u32(GAME + 4) + 0xD4));
    }
    u32 s6 = CI(0x800B3F50u, "", "object_bytes_sum_global", 0) * 2 + 10;
    mesg_setup(0xB);
    u32 s7 = pp_ld_u32(0x8011AD7Cu) + 5;
    for (u32 k = 0; k != 4; k++) {
        if (pp_ld_s8(0x8011AD40u + k) == 0) continue;
        u32 a2 = k == pp_ld_u32(0x8011AD44u) ? 0x16u : 1u;
        CV(0x800B74A0u, "i", "dispatch_handler", 1, A(a2));
        u32 nm = pp_ld_u32(pp_ld_u32(GAME + 0x10) + 4u * pp_ld_u16(pp_ld_u32(GAME + 0xC) + 0x52) + 4 * k);
        s32 xr = (s16)(pp_ld_u32(0x8011AD7Cu) - 5);
        u32 w = CI(0x800B3FA4u, "ii", "object_manager_update", 2, A(nm), A(0xFFFFFFFFu));
        s32 y = (s16)s6;
        CV(0x800B71D4u, "iii", "state_utility", 3, A((u32)(s32)(s16)((u32)xr - w)), A((u32)y), A(nm));
        if (k == 0)
            player_value(buf, 0x8012263Cu, 0x80122644u, 0x80122648u, 0x8011AD4Cu, s7, (u32)y);
        else if (k == 1)
            player_value(buf, 0x8012264Cu, 0x80122654u, 0x80122658u, 0x8011AD50u, s7, (u32)y);
        s6 += CI(0x800B3F50u, "", "object_bytes_sum_global", 0);
    }
    CV(0x800ED66Cu, "f", "func_800ED66C", 1, pp_af(-1.0f));
    u32 a = pp_ld_u32(0x801146BCu), b = pp_ld_u32(0x801146C0u);
    pp_st_u32(0x80118E28u, a);
    pp_st_u32(0x80118E2Cu, b);
    pp_st_u32(fp + 0x88, a);
    pp_st_u32(fp + 0x8C, b);
    CV(0x800B65B4u, "f", "render_helper", 1, pp_af(-1.0f));
    return 1;
}

#define RET0 PPRet r; memset(&r, 0, sizeof r)
static PPRet t_video(const PPArg *a) { RET0; r.i = (u32)fe_video_draw(a[0].v.i); return r; }
static PPRet t_videoadj(const PPArg *a) { RET0; (void)a; fe_video_adjust(); return r; }
static const PPPortInfo vd_8010F218 = { "fe_video_draw", 0x8010F218u, "i", 'i', 32, t_video, 'h' };
static const PPPortInfo vd_8010EA08 = { "fe_video_adjust", 0x8010EA08u, "", 'v', 32, t_videoadj, 'h' };
const PPPortInfo *const fe10_video_entries[] = { &vd_8010F218, &vd_8010EA08, NULL };

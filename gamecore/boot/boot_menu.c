/* gamecore/boot/boot_menu.c — front-end overlay (image A) functions of the
 * main menu (state 0x10), hand-ported 1:1 from the ROM disassembly
 * (tools/playable/mdis.py ADDR fn --dump dumps/m64ctl/c1.bin) in the boot
 * reach order (docs/072). Registered through boot_overlay_add(.., 1) by
 * boot_frontend_install().
 *
 * Data (overlay .data/.bss, all read from the mirror, nothing compiled in):
 *   0x803B6610  ten 0x3C-byte menu-row records R[k] (k = 0..9; the enter
 *               function walks 18 of them, the last 8 overlapping the
 *               scenery records below):
 *                 +0x00 s32 string id (index into the pointer table 0x803B65F0)
 *                 +0x04 s32 object handle (-1 = none)    +0x06 its s16 low half
 *                 +0x08 f32 highlight (eased to the selected / unselected level)
 *                 +0x0C 0x24-byte transform (copy of the identity 0x8011418C)
 *                 +0x30/+0x34/+0x38 f32 x / y / z
 *   0x803B6A48  "set up" flag (the draw does nothing while 0)
 *   0x803B6A4C  "snap" flag: the first update after enter jumps the
 *               highlights to their end values, then clears it
 *   0x803B6A50  f32 scale            0x803B6A54 f32 row spacing
 *   0x803B6A58  f32 x0  0x803B6A5C f32 y0  0x803B6A60 f32 z  0x803B6A64 f32 depth
 *   0x803B6A68  selected row          0x803B6A70 confirm (main menu)
 *   0x803B93C4.. rodata constants (rates, levels, angles)
 *   0x803BAC1C / 0x803BAC60  f32 follow speeds of the two moving markers
 *   0x8002EB94  f32 frame time (s)    0x80140BDC  u8 language (1-based)
 */
#include "boot.h"

#define CI(addr, sig, lbl, n, ...) pp_call_i(addr, sig, lbl, n, ##__VA_ARGS__)
#define CV(addr, sig, lbl, n, ...) pp_call_v(addr, sig, lbl, n, ##__VA_ARGS__)
#define A pp_ai

static u32 fbits(f32 f) { u32 u; memcpy(&u, &f, 4); return u; }

/* (s8)(language byte - 1): the string-table column every text lookup uses */
static u32 lang(void) { return (u32)(s32)(s8)(pp_ld_u8(0x80140BDCu) - 1); }

static void copy_ident(u32 dst, u32 n)
{
    CI(0x80007C68u, "iii", "memcpy", 3, A(dst), A(0x8011418Cu), A(n));
}

/* text object for `str` (0x800B24EC: a0 string, a1 out (fp+off), 0,
 * language, stack word 1) bound to the object whose s16 handle is at `hp`
 * (read after the call: 0x8008D870 (*hp, v0, -1)) */
static void bind_text(u32 fp, u32 out, u32 str, u32 hp)
{
    u32 l = lang();
    pp_st_u32(fp + 0x10, 1);
    u32 v = CI(0x800B24ECu, "iiiii", "func_800B24EC", 5, A(str), A(out), A(0), A(l), A(1));
    CV(0x8008D870u, "iii", "func_8008D870", 3, A((u32)(s32)pp_ld_s16(hp)), A(v), A(0xFFFFFFFFu));
}

/* 0x8038FFD8 (main menu enter, first pass of 0x80390418 while 0x803B65DC
 * == 0). Speed set-up as the menu handler (non-race sub-mode < 13:
 * 0x800C92DC (0x80146114 / 10, 0x803B93DC), 0x800C9194 (6, 1)), then
 * 0x800B8374; the 18 row records from 0x803B6610 whose object handle is -1
 * get an identity transform, their string object (0x80092E2C (table
 * 0x803B65F0[id], 0, language, 1), 0x8008E398 (.., +0xC, -1, 0x42000 for
 * ids 0 / 1 else 0) -> +4) and the 4-byte style 0x803B6A74 (0x8008E06C).
 * Then the fixed scenery: three text objects (strings 0x803B8CE0 / 8CF0 /
 * 8CF4 / 8CF8) with transforms 0x803B68B0 / 68EC / 6928 / 6964 / 69A0, their
 * positions and angles (rodata 0x803B93E0..0x803B93FC); 0x803B6A48 =
 * 0x803B6A4C = 1, 0x800B82C8, menu music (0x800B37E8 (0, 0, 0x803B65B8, 1)
 * -> 0x803B65E0), confirm 0x803B6A70 = 0, 0x800B6138; with 0x801164A1 == 0
 * the button-sequence matcher is armed (0x803B4278 = 0x803B41D4, window
 * 0x803B427C = 0.0, position 0x803B4280 = 0). 0x803B65DC = 1.
 * The ROM function saves only ra (it uses s0..s7 / fp / f20..f26 without
 * saving them; its only caller saves them). */
void fe_menu_enter(void)
{
    PP_FRAME_ROM(fp, 0x58);
    const u32 g = 0x80146108u;
    if (pp_ld_s8(g + 0xE) < 0xD) {
        f32 a = (f32)pp_ld_s8(g + 0xC) / 10.0f;
        CV(0x800C92DCu, "ff", "speed_mode0_wrapper", 2, pp_af(a), pp_af(pp_ld_f32(0x803B93DCu)));
        CV(0x800C9194u, "ii", "sync_entry_register", 2, A(6), A(1));
    }
    CV(0x800B8374u, "", "particle_lifetime_set", 0);
    pp_st_u32(fp + 0x4C, pp_ld_u32(0x803B6A74u));
    for (u32 r = 0x803B6610u; r != 0x803B6A48u; r += 0x3C) {
        if (pp_ld_s32(r + 4) != -1) continue;
        copy_ident(r + 0xC, 0x30);
        u32 str = pp_ld_u32(0x803B65F0u + pp_ld_u32(r) * 4);
        u32 s = CI(0x80092E2Cu, "iiii", "string_copy_format", 4, A(str), A(0), A(lang()), A(1));
        u32 id = pp_ld_u32(r);
        u32 fl = (id == 0 || id == 1) ? 0x42000u : 0u;
        u32 h = CI(0x8008E398u, "iiii", "sign_extend_call", 4, A(s), A(r + 0xC), A(0xFFFFFFFFu), A(fl));
        pp_st_u32(r + 4, h);
        CV(0x8008E06Cu, "ii", "func_8008E06C", 2, A((u32)(s32)(s16)h), A(fp + 0x4C));
    }
    const u32 R = 0x803B6610u;
    bind_text(fp, fp + 0x46, 0x803B8CE0u, R + 0x29A);
    copy_ident(0x803B68B0u, 0x24);
    f32 f20 = pp_ld_f32(0x803B93E0u);
    CV(0x800B5898u, "fi", "func_800B5898", 2, pp_af(f20), A(0x803B68B0u));
    pp_st_f32(R + 0x2C8, 115.0f);
    pp_st_f32(R + 0x2C4, 0.0f);
    pp_st_f32(R + 0x2CC, 200.0f);
    bind_text(fp, fp + 0x46, 0x803B8CF0u, R + 0x2D6);
    copy_ident(0x803B68ECu, 0x24);
    CV(0x800B5898u, "fi", "func_800B5898", 2, pp_af(f20), A(0x803B68ECu));
    f32 f22 = 100.0f, f24 = pp_ld_f32(0x803B93E4u);
    pp_st_f32(R + 0x308, f22);
    pp_st_f32(R + 0x304, f24);
    pp_st_f32(R + 0x300, pp_ld_f32(0x803B93E8u));
    CV(0x8008B32Cu, "iif", "func_8008B32C", 3, A(0x803B68ECu), A(0x803B68ECu), pp_af(0.5f));
    copy_ident(0x803B6928u, 0x24);
    CV(0x800B5898u, "fi", "func_800B5898", 2, pp_af(f20), A(0x803B6928u));
    CV(0x800B5940u, "fi", "func_800B5940", 2, pp_af(pp_ld_f32(0x803B93ECu)), A(0x803B6928u));
    pp_st_f32(R + 0x340, f24);
    pp_st_f32(R + 0x344, f22);
    pp_st_f32(R + 0x33C, pp_ld_f32(0x803B93F0u));
    bind_text(fp, fp + 0x46, 0x803B8CF4u, R + 0x34E);
    copy_ident(0x803B6964u, 0x24);
    CV(0x800B5898u, "fi", "func_800B5898", 2, pp_af(f20), A(0x803B6964u));
    f24 = pp_ld_f32(0x803B93F4u);
    pp_st_f32(R + 0x380, f22);
    pp_st_f32(R + 0x37C, f24);
    pp_st_f32(R + 0x378, pp_ld_f32(0x803B93F8u));
    CV(0x8008B32Cu, "iif", "func_8008B32C", 3, A(0x803B6964u), A(0x803B6964u), pp_af(0.5f));
    copy_ident(0x803B69A0u, 0x24);
    CV(0x800B5898u, "fi", "func_800B5898", 2, pp_af(f20), A(0x803B69A0u));
    pp_st_f32(R + 0x3B8, f24);
    pp_st_f32(R + 0x3BC, f22);
    pp_st_f32(R + 0x3B4, pp_ld_f32(0x803B93FCu));
    bind_text(fp, fp + 0x46, 0x803B8CF8u, R + 0x3C6);
    pp_st_u32(0x803B6A48u, 1);
    pp_st_u32(0x803B6A4Cu, 1);
    CV(0x800B82C8u, "", "particle_velocity_set", 0);
    pp_st_u32(0x803B65E0u, CI(0x800B37E8u, "iiii", "sound_control", 4, A(0), A(0), A(0x803B65B8u), A(1)));
    pp_st_u32(0x803B6A70u, 0);
    CV(0x800B6138u, "", "entity_audio_update", 0);
    if (pp_ld_s8(0x801164A1u) == 0) {
        pp_st_u32(0x803B4278u, 0x803B41D4u);
        pp_st_f32(0x803B427Cu, 0.0f);
        pp_st_u32(0x803B4280u, 0);
    }
    pp_st_u8(0x803B65DCu, 1);
}

/* follow-speed limiter of a moving marker (two copies in the ROM: speed
 * 0x803BAC1C on the y of the selection bar, 0x803BAC60 on the x of the
 * player-count marker). pos = the record's coordinate, tgt = the previous
 * frame's value of it, f2 = scale *(0x803B6A50). The speed follows
 * |pos - tgt| * 60 / 10 when that exceeds it, clamped to [180 * f2, 540 * f2];
 * then the coordinate moves from tgt by at most speed * dt, else (within
 * one step) stays and the speed drops to 180 * f2. Also the SELECT MODE
 * screen's selection bar (boot_mode.c, speed 0x803BAC18). */
void fe_marker_follow(u32 spd, u32 pos, f32 tgt, f32 f2)
{
    const f32 f22 = 60.0f, f24 = 10.0f, f30 = 180.0f;
    const u32 dt = 0x8002EB94u;
    f32 f18 = pp_ld_f32(pos);
    f32 f16 = fabsf(f18 - tgt);
    f32 f12 = pp_ld_f32(spd);
    if (f12 < (f16 * f22) / f24) {
        f32 f14 = 540.0f * f2, f0 = f30 * f2;
        pp_st_f32(spd, (f16 * f22) / f24);
        f12 = pp_ld_f32(spd);
        if (f12 < f14) pp_st_f32(spd, f12); else pp_st_f32(spd, f14);
        f12 = pp_ld_f32(spd);
        if (f0 < f12) pp_st_f32(spd, f12); else pp_st_f32(spd, f0);
        f12 = pp_ld_f32(spd);
    }
    if (tgt + f12 * pp_ld_f32(dt) < f18) {
        pp_st_f32(pos, tgt + f12 * pp_ld_f32(dt));
    } else if (f18 < tgt - f12 * pp_ld_f32(dt)) {
        pp_st_f32(pos, tgt - f12 * pp_ld_f32(dt));
    } else {
        pp_st_f32(spd, f30 * f2);
    }
}

/* 0x8038F79C (main menu per-frame update, called by 0x80390418 every
 * frame): nothing while 0x803B6A48 == 0. Per row k = 0..9 (record R[k],
 * y from 0x803B6A5C stepping down by 0x803B6A54 * scale per enabled row):
 * a disabled row (0x8038F744) is hidden (0x8008AE8C (handle, 0, 15)); an
 * enabled one shown (0x8008B0D8 (handle, 0, 15)), its highlight eased
 * (rate 0x803B93C4 * dt) up to 0x803B93D0 when selected, down to 0 when not
 * (snap with 0x803B6A4C), its position (x0, y, z) and scale applied
 * (0x8008B32C), angle highlight - 0x803B93C8 (0x800B5898), its text style
 * 0x803B8D00 (lit) / 0x803B8D10; row 0 also places the player-count marker
 * (record +0x25C, 160 * scale right of the row, 0x803B93CC scaled; text
 * 0x803B8D18 / 0x803B8D28). Then the spinning selection bar (record
 * +0x3C8.., angle += 0x803B93D4 * dt modulo, at the selected row's y) and
 * the player-count marker (record +0x41C.., x = 72 + 22.5 * players) follow
 * their targets (marker_follow) unless snapping; the menu title (record
 * +0x400, text 0x803B8D30 / 0x803B8D38) and the logo 0x803B6A18
 * (0x800FD754 (0x8011418C, .., 0.6, f, f)). 0x803B6A4C = 0. */
void fe_menu_update(void)
{
    PP_FRAME_ROM(fp, 0x60);
    if (pp_ld_u32(0x803B6A48u) == 0) return;
    const u32 R = 0x803B6610u, dt = 0x8002EB94u, sc = 0x803B6A50u;
    f32 f20 = pp_ld_f32(0x803B6A5Cu);
    const f32 f30 = pp_ld_f32(0x803B93C4u), f28 = pp_ld_f32(0x803B93C8u), f24 = pp_ld_f32(0x803B93CCu);
    const f32 f26 = 0.0f, f22 = pp_ld_f32(0x803B93D0u);
    pp_st_f32(fp + 0x34, f20);
    u32 r = R;
    for (s32 k = 0; k != 10; k++, r += 0x3C) {
        if (CI(0x8038F744u, "i", "menu_row_enabled", 1, A((u32)k)) == 0) {
            CV(0x8008AE8Cu, "iii", "model_data_load", 3, A(pp_ld_u32(r + 4)), A(0), A(0xF));
            continue;
        }
        CV(0x8008B0D8u, "iii", "model_transform_setup", 3, A(pp_ld_u32(r + 4)), A(0), A(0xF));
        u32 s2 = r + 0xC;
        if ((u32)k == pp_ld_u32(0x803B6A68u)) {
            f32 f0 = pp_ld_f32(r + 8);
            if (f0 < f22) {
                pp_st_f32(r + 8, f0 + f30 * pp_ld_f32(dt));
                f0 = pp_ld_f32(r + 8);
            }
            if (f22 < f0) pp_st_f32(r + 8, f22);
            else if (pp_ld_u32(0x803B6A4Cu) == 1) pp_st_f32(r + 8, f22);
            pp_st_f32(fp + 0x34, f20);
        } else {
            f32 f0 = pp_ld_f32(r + 8);
            if (f26 < f0) {
                pp_st_f32(r + 8, f0 - f30 * pp_ld_f32(dt));
                f0 = pp_ld_f32(r + 8);
            }
            if (f0 < f26) pp_st_f32(r + 8, f26);
            else if (pp_ld_u32(0x803B6A4Cu) == 1) pp_st_f32(r + 8, f26);
        }
        pp_st_f32(r + 0x34, f20);
        pp_st_f32(r + 0x30, pp_ld_f32(0x803B6A58u));
        pp_st_f32(r + 0x38, pp_ld_f32(0x803B6A60u));
        CV(0x8008B32Cu, "iif", "func_8008B32C", 3, A(0x8011418Cu), A(s2), pp_af(pp_ld_f32(sc)));
        CV(0x800B5898u, "fi", "func_800B5898", 2, pp_af(pp_ld_f32(r + 8) - f28), A(s2));
        bind_text(fp, fp + 0x3E, f28 < pp_ld_f32(r + 8) ? 0x803B8D00u : 0x803B8D10u, r + 6);
        if (k == 0) {
            f32 f2 = pp_ld_f32(sc);
            pp_st_f32(R + 0x260, pp_ld_f32(r + 8));
            pp_st_f32(R + 0x28C, pp_ld_f32(R + 0x34));
            pp_st_f32(R + 0x288, pp_ld_f32(R + 0x30) + 160.0f * f2);
            pp_st_f32(R + 0x290, pp_ld_f32(R + 0x38));
            pp_st_f32(R + 0x288, pp_ld_f32(R + 0x288) * f24);
            pp_st_f32(R + 0x28C, pp_ld_f32(R + 0x28C) * f24);
            pp_st_f32(R + 0x290, pp_ld_f32(R + 0x290) * f24);
            CV(0x8008B32Cu, "iif", "func_8008B32C", 3, A(0x8011418Cu), A(0x803B6874u), pp_af(f2));
            CV(0x800B5898u, "fi", "func_800B5898", 2, pp_af(pp_ld_f32(R + 0x260) - f28), A(0x803B6874u));
            bind_text(fp, fp + 0x3E, f28 < pp_ld_f32(R + 0x260) ? 0x803B8D18u : 0x803B8D28u, R + 0x25E);
        }
        f20 = f20 - pp_ld_f32(0x803B6A54u) * pp_ld_f32(sc);
    }
    /* selection bar: spin, then follow the selected row's y */
    CI(0x80007C68u, "iii", "memcpy", 3, A(fp + 0x44), A(0x803B6A00u), A(0xC));
    {
        f32 f2 = pp_ld_f32(0x803B93D4u);
        pp_st_f32(R + 0x3C8, pp_ld_f32(R + 0x3C8) + f2 * pp_ld_f32(dt));
        f32 f0 = pp_ld_f32(R + 0x3C8);
        if (f2 < f0) pp_st_f32(R + 0x3C8, f0 - f2);
    }
    f32 f2 = pp_ld_f32(sc);
    {
        f32 z = pp_ld_f32(0x803B6A60u), d = pp_ld_f32(0x803B6A64u);
        pp_st_f32(R + 0x3F8, d);
        pp_st_f32(R + 0x3F0, (pp_ld_f32(0x803B6A58u) * d) / z + -60.0f * f2);
        pp_st_f32(R + 0x3F4, (pp_ld_f32(fp + 0x34) * d) / z);
    }
    if (pp_ld_u32(0x803B6A4Cu) == 0) fe_marker_follow(0x803BAC1Cu, R + 0x3F4, pp_ld_f32(fp + 0x48), f2);
    CV(0x8008B32Cu, "iif", "func_8008B32C", 3, A(0x8011418Cu), A(0x803B69DCu), pp_af(pp_ld_f32(0x803B93D8u) * f2));
    CV(0x800B5940u, "fi", "func_800B5940", 2, pp_af(pp_ld_f32(R + 0x3C8)), A(0x803B69DCu));
    CV(0x800B5898u, "fi", "func_800B5898", 2, pp_af(f28), A(0x803B69DCu));
    /* player-count marker */
    CI(0x80007C68u, "iii", "memcpy", 3, A(fp + 0x44), A(0x803B6A3Cu), A(0xC));
    {
        f32 z = pp_ld_f32(0x803B6A60u), n = (f32)pp_ld_s16(0x8014A108u);
        f2 = pp_ld_f32(sc);
        f32 d = pp_ld_f32(0x803B6A64u);
        f32 off = (72.0f + n * 22.5f) * f2;
        pp_st_f32(R + 0x42C, (pp_ld_f32(0x803B6A58u) * d) / z + off);
        pp_st_f32(R + 0x434, d);
        pp_st_f32(R + 0x430, (pp_ld_f32(0x803B6A5Cu) * d) / z);
    }
    if (pp_ld_u32(0x803B6A4Cu) == 0) fe_marker_follow(0x803BAC60u, R + 0x42C, pp_ld_f32(fp + 0x44), f2);
    bind_text(fp, fp + 0x3E, f28 < pp_ld_f32(R + 8) ? 0x803B8D30u : 0x803B8D38u, R + 0x402);
    {   /* the ROM's f26 is the bar's scale constant by now (0x803B93D8) */
        f32 k = pp_ld_f32(0x803B93D8u);
        pp_st_f32(fp + 0x10, k);
        CV(0x800FD754u, "iifff", "func_800FD754", 5, A(0x8011418Cu), A(0x803B6A18u), pp_af(0.6f), pp_af(k), pp_af(k));
    }
    CV(0x8008B32Cu, "iif", "func_8008B32C", 3, A(0x803B6A18u), A(0x803B6A18u), pp_af(pp_ld_f32(sc)));
    CV(0x800B5898u, "fi", "func_800B5898", 2, pp_af(pp_ld_f32(R + 8) + f28), A(0x803B6A18u));
    pp_st_u32(0x803B6A4Cu, 0);
}

#define RET0 PPRet r; memset(&r, 0, sizeof r)
static PPRet t_enter(const PPArg *a) { RET0; (void)a; fe_menu_enter(); return r; }
static PPRet t_update(const PPArg *a) { RET0; (void)a; fe_menu_update(); return r; }
const PPPortInfo fe_8038FFD8 = { "fe_menu_enter", 0x8038FFD8u, "", 'v', 32, t_enter, 'h' };
const PPPortInfo fe_8038F79C = { "fe_menu_update", 0x8038F79Cu, "", 'v', 32, t_update, 'h' };

/* ---- main-menu screen draw (UI element callback) --------------------------- */

/* 0x800BEA3C (struct of two words passed by value in a0 / a1: the ROM also
 * stores them into its own outgoing-argument home slots sp+0 / sp+4) with
 * the text-shadow pair *(0x801146BC) / *(0x801146C0) */
static void shadow_set(u32 fp)
{
    u32 a0 = pp_ld_u32(0x801146BCu), a1 = pp_ld_u32(0x801146C0u);
    pp_st_u32(fp + 0, a0);
    pp_st_u32(fp + 4, a1);
    CV(0x800BEA3Cu, "ii", "func_800BEA3C", 2, A(a0), A(a1));
}

/* title_pos_calc 0x800A6244 (idx 0, node, gfx state 0x80150B70, no camera
 * output, screen xy -> fp + 0x38) */
static void menu_pos(u32 fp, u32 node)
{
    pp_st_u32(fp + 0x10, fp + 0x38);
    CV(0x800A6244u, "iiiii", "title_pos_calc", 5, A(0), A(node), A(0x80150B70u), A(0), A(fp + 0x38));
}

/* the row's label: string table *(0x8017A4F0) indexed by the language
 * column *(*(0x8017A4EC) + 0x28) (u16) and the row */
static u32 row_label(s32 i)
{
    u32 def = pp_ld_u32(0x8017A4ECu), tab = pp_ld_u32(0x8017A4F0u);
    return pp_ld_u32(tab + (u32)pp_ld_u16(def + 0x28) * 4 + (u32)i * 4);
}

/* 0x803ADDA8 (the 3D main menu's text layer, called by 0x803AE1C0 when the
 * menu is set up): title *(*(0x8017A4E4) + 0x9C) centred (0x800B71A0) at the
 * projected position of 0x803B68D4, style 13 / colour 1; per enabled row
 * (0x8038F744) whose highlight R[k]+8 is not inside the hidden window
 * (0x803B99CC, 0x803B99C8): fade 0x800ED66C (128.0 inside the window
 * (0x803B99C4, 0x803B99C0), else -1.0), shadow + colour (RGBA E0E0E0FF below
 * 0x803B99D0, else colour 0x16), the label at the projected R[k]+0x30, 35 px
 * left; row 0 also the four player-count digits ("%d" 0x803B8CDC, 16 px
 * apart, from the projection of 0x803B6898 - 18 px): colour 3 for digits
 * past the connected pads 0x803B6A6C, 0x16 for the current count 0x8014A108
 * unless a row is selected (0x803B6A68 != 0), else 0. The ROM function saves
 * only ra (its caller saves s0..s7 / f20..f30). */
void fe_menu_draw_3d(void)
{
    PP_FRAME_ROM(fp, 0x70);
    CV(0x800B65B4u, "f", "render_helper", 1, pp_af(0.0f));
    CV(0x800B669Cu, "ii", "func_800B669C", 2, A(0), A(1));
    menu_pos(fp, 0x803B68D4u);
    f32 f20 = (f32)pp_ld_s16(fp + 0x3A);
    s32 s2 = pp_ld_s16(fp + 0x38);
    CI(0x800B42F0u, "i", "object_create", 1, A(0xD));
    CV(0x800B74A0u, "i", "dispatch_handler", 1, A(1));
    u32 cx = CI(0x800B71A0u, "ii", "text_center_x", 2, A(pp_ld_u32(pp_ld_u32(0x8017A4E4u) + 0x9C)), A((u32)(s32)(s16)s2));
    CV(0x800B71D4u, "iii", "state_utility", 3, A((u32)(s32)(s16)cx), A((u32)(s32)(s16)pp_f2i_s32(f20)),
       A(pp_ld_u32(pp_ld_u32(0x8017A4E4u) + 0x9C)));
    CI(0x800B42F0u, "i", "object_create", 1, A(0xA));
    const f32 f30 = pp_ld_f32(0x803B99C0u), f28 = pp_ld_f32(0x803B99C4u);
    const f32 f26 = pp_ld_f32(0x803B99C8u), f24 = pp_ld_f32(0x803B99CCu), f22 = -1.0f;
    for (s32 i = 0; i != 10; i++) {
        pp_st_s32(fp + 0x6C, i);
        if (CI(0x8038F744u, "i", "menu_row_enabled", 1, A((u32)i)) == 0) continue;
        u32 rec = (u32)i * 0x3C + 0x803B6610u;
        f32 f0 = pp_ld_f32(rec + 8);
        if (f24 < f0 && f0 < f26) continue;
        if (f28 < f0 && f0 < f30) CV(0x800ED66Cu, "f", "func_800ED66C", 1, pp_af(128.0f));
        else CV(0x800ED66Cu, "f", "func_800ED66C", 1, pp_af(f22));
        if (pp_ld_f32(rec + 8) < pp_ld_f32(0x803B99D0u)) {
            shadow_set(fp);
            CV(0x800B7360u, "iiii", "set_text_rgba", 4, A(0xE0), A(0xE0), A(0xE0), A(0xFF));
        } else {
            shadow_set(fp);
            CV(0x800B74A0u, "i", "dispatch_handler", 1, A(0x16));
        }
        menu_pos(fp, rec + 0x30);
        f20 = (f32)pp_ld_s16(fp + 0x3A);
        s2 = pp_ld_s16(fp + 0x38) - 0x23;
        CV(0x800B71D4u, "iii", "state_utility", 3, A((u32)(s32)(s16)s2), A((u32)(s32)(s16)pp_f2i_s32(f20)), A(row_label(i)));
        if (i != 0) continue;              /* the ROM reloads i from sp+0x6C */
        menu_pos(fp, 0x803B6898u);
        f20 = (f32)pp_ld_s16(fp + 0x3A);
        s2 = pp_ld_s16(fp + 0x38) - 0x12;
        s32 y = (s16)pp_f2i_s32(f20);
        for (s32 j = 0; j != 4; j++, s2 += 0x10) {
            CV(0x800B4360u, "iii", "sprintf_wrapper", 3, A(fp + 0x3C), A(0x803B8CDCu), A((u32)(j + 1)));
            u32 col;
            if (pp_ld_u32(0x803B6A68u) != 0) col = j < pp_ld_s32(0x803B6A6Cu) ? 0 : 3;
            else if (!(j < pp_ld_s32(0x803B6A6Cu))) col = 3;
            else col = j + 1 == pp_ld_s16(0x8014A108u) ? 0x16 : 0;
            CV(0x800B74A0u, "i", "dispatch_handler", 1, A(col));
            u32 dx = CI(0x800B71A0u, "ii", "text_center_x", 2, A(fp + 0x3C), A((u32)(s32)(s16)s2));
            CV(0x800B71D4u, "iii", "state_utility", 3, A((u32)(s32)(s16)dx), A((u32)y), A(fp + 0x3C));
        }
    }
    pp_st_s32(fp + 0x6C, 10);
    CV(0x800ED66Cu, "f", "func_800ED66C", 1, pp_af(f22));
    CV(0x800B669Cu, "ii", "func_800B669C", 2, A(0), A(3));
    shadow_set(fp);
    CV(0x800B65B4u, "f", "render_helper", 1, pp_af(f22));
}

/* 0x803AE1C0 (UI element draw callback of the main menu, element arg in
 * a0): the 3D menu's text (0x803ADDA8) when it is set up (0x803B6A48 == 1);
 * else a flat list: title *(*(0x8017A4E4) + 0x9C) at (160, 10), then from
 * y = 40 every enabled row's label at x 160 (selected 0x803B6A68: colour
 * 0x16, else RGBA E0E0E0FF), 22.5 px apart; row 0 adds the digits 1..4
 * ("%d" 0x803B8CD8) from x 230, 16 px apart: grey 404040FF except the
 * current count 0x8014A108 (colour 0x16 with no row selected, else black
 * shadow one pixel down-right and E0E0E0FF). Returns 1. */
s32 fe_menu_screen(u32 elem)
{
    PP_FRAME_ROM(fp, 0xC0);
    pp_st_u32(fp + 0xC0, elem);
    if (pp_ld_u32(0x803B6A48u) == 1) {
        CV(0x803ADDA8u, "", "menu_draw_3d", 0);
        return 1;
    }
    CV(0x800B65B4u, "f", "render_helper", 1, pp_af(0.0f));
    CV(0x800B669Cu, "ii", "func_800B669C", 2, A(1), A(3));
    CI(0x800B42F0u, "i", "object_create", 1, A(0xD));
    CV(0x800B74A0u, "i", "dispatch_handler", 1, A(1));
    CV(0x800B71D4u, "iii", "state_utility", 3, A(0xA0), A((u32)(s32)(s16)pp_f2i_s32(10.0f)),
       A(pp_ld_u32(pp_ld_u32(0x8017A4E4u) + 0x9C)));
    CI(0x800B3F50u, "", "object_bytes_sum_global", 0);
    CI(0x800B42F0u, "i", "object_create", 1, A(0xA));
    f32 f20 = 40.0f;
    for (s32 i = 0; i != 10; i++) {
        pp_st_s32(fp + 0xBC, i);
        if (CI(0x8038F744u, "i", "menu_row_enabled", 1, A((u32)i)) == 0) continue;
        if ((u32)i == pp_ld_u32(0x803B6A68u)) CV(0x800B74A0u, "i", "dispatch_handler", 1, A(0x16));
        else CV(0x800B7360u, "iiii", "set_text_rgba", 4, A(0xE0), A(0xE0), A(0xE0), A(0xFF));
        s32 y = (s16)pp_f2i_s32(f20);
        CV(0x800B71D4u, "iii", "state_utility", 3, A(0xA0), A((u32)y), A(row_label(i)));
        if (i == 0) {                      /* the ROM reloads i from sp+0xBC */
            s32 x = 0xE6;
            for (s32 j = 0; j != 4; j++, x += 0x10) {
                CV(0x800B4360u, "iii", "sprintf_wrapper", 3, A(fp + 0x8C), A(0x803B8CD8u), A((u32)(j + 1)));
                if (pp_ld_u32(0x803B6A68u) == 0) {
                    if (j + 1 == pp_ld_s16(0x8014A108u)) CV(0x800B74A0u, "i", "dispatch_handler", 1, A(0x16));
                    else CV(0x800B7360u, "iiii", "set_text_rgba", 4, A(0x40), A(0x40), A(0x40), A(0xFF));
                } else if (j + 1 == pp_ld_s16(0x8014A108u)) {
                    s32 sy = (s16)pp_f2i_s32(f20 + 1.0f);
                    CV(0x800B7360u, "iiii", "set_text_rgba", 4, A(0), A(0), A(0), A(0xFF));
                    CV(0x800B71D4u, "iii", "state_utility", 3, A((u32)(s32)(s16)(x + 1)), A((u32)sy), A(fp + 0x8C));
                    CV(0x800B7360u, "iiii", "set_text_rgba", 4, A(0xE0), A(0xE0), A(0xE0), A(0xFF));
                } else {
                    CV(0x800B7360u, "iiii", "set_text_rgba", 4, A(0x40), A(0x40), A(0x40), A(0xFF));
                }
                CV(0x800B71D4u, "iii", "state_utility", 3, A((u32)(s32)(s16)x), A((u32)y), A(fp + 0x8C));
            }
        }
        f20 = f20 + 22.5f;
    }
    pp_st_s32(fp + 0xBC, 10);
    CV(0x800ED66Cu, "f", "func_800ED66C", 1, pp_af(-1.0f));
    CV(0x800B669Cu, "ii", "func_800B669C", 2, A(0), A(3));
    shadow_set(fp);
    CV(0x800B65B4u, "f", "render_helper", 1, pp_af(-1.0f));
    return 1;
}

/* ---- main-image UI helper reached from the front end ----------------------- */

/* title_pos_calc 0x800A6244 (main image; registry label "brake_light_update"
 * is wrong): project the 3D UI point `node` through the gfx state `gfx`
 * (camera matrix at +0, position at +0x24) for screen record idx
 * (0x8017A510 + idx * 0x48: scales +0x1C/+0x20, aspect +0x24/+0x28, centre
 * +0x2C/+0x30). Camera-space p = M (node - pos) (0x800A61B0), depth clamped
 * to >= 2.5; x = p.x / d * sx * ax + cx, y = cy - p.y / d * sy * ay, each
 * stored as s16 at xy (below -32768.0 -> 0x8000, above the limits
 * *(0x80123BD4) / *(0x80123BD8) -> 0x7FFF); p -> cam when cam != 0. */
void fe_title_pos_calc(u32 idx, u32 node, u32 gfx, u32 cam, u32 xy)
{
    PP_FRAME_ROM(fp, 0x48);
    pp_st_u32(fp + 0x48, idx);
    pp_st_f32(fp + 0x3C, pp_ld_f32(node) - pp_ld_f32(gfx + 0x24));
    pp_st_f32(fp + 0x40, pp_ld_f32(node + 4) - pp_ld_f32(gfx + 0x28));
    pp_st_u32(fp + 0x54, cam);
    pp_st_f32(fp + 0x44, pp_ld_f32(node + 8) - pp_ld_f32(gfx + 0x2C));
    CV(0x800A61B0u, "iii", "mtx3_mul_vec", 3, A(fp + 0x3C), A(fp + 0x24), A(gfx));
    if (pp_ld_f32(fp + 0x2C) < 2.5f) pp_st_f32(fp + 0x2C, 2.5f);
    f32 inv = 1.0f / pp_ld_f32(fp + 0x2C);
    u32 rec = pp_ld_u32(fp + 0x48) * 0x48 + 0x8017A510u;
    f32 x = pp_ld_f32(fp + 0x24) * inv * pp_ld_f32(rec + 0x1C) * pp_ld_f32(rec + 0x24) + pp_ld_f32(rec + 0x2C);
    pp_st_f32(fp + 0x34, x);
    f32 y = pp_ld_f32(rec + 0x30) - pp_ld_f32(fp + 0x28) * inv * pp_ld_f32(rec + 0x20) * pp_ld_f32(rec + 0x28);
    pp_st_f32(fp + 0x38, y);
    if (x < -32768.0f) pp_st_u16(xy, 0x8000);
    else if (pp_ld_f32(0x80123BD4u) < pp_ld_f32(fp + 0x34)) pp_st_u16(xy, 0x7FFF);
    else pp_st_u16(xy, (u16)pp_f2i_s32(pp_ld_f32(fp + 0x34)));
    f32 y2 = pp_ld_f32(fp + 0x38);
    if (y2 < -32768.0f) pp_st_u16(xy + 2, 0x8000);
    else if (pp_ld_f32(0x80123BD8u) < y2) pp_st_u16(xy + 2, 0x7FFF);
    else pp_st_u16(xy + 2, (u16)pp_f2i_s32(pp_ld_f32(fp + 0x38)));
    cam = pp_ld_u32(fp + 0x54);
    if (cam != 0) {
        pp_st_f32(cam, pp_ld_f32(fp + 0x24));
        pp_st_f32(cam + 4, pp_ld_f32(fp + 0x28));
        pp_st_f32(cam + 8, pp_ld_f32(fp + 0x2C));
    }
}

/* 0x8008E398 (main image; registry label "sign_extend_call"): returns
 * 0x8008E26C (a0, a1, (s16)a2, a3) — the object-create wrapper the main
 * menu's row set-up stores the handle of. The generated port in the
 * registry is declared 'v' and drops this return value (docs/072 sec. 7);
 * the boot dispatch uses this one. */
s32 fe_object_create_s16(u32 a0, u32 a1, u32 a2, u32 a3)
{
    PP_FRAME_ROM(fp, 0x18); (void)fp;
    return (s32)CI(0x8008E26Cu, "iiii", "func_8008E26C", 4, A(a0), A(a1), A((u32)(s32)(s16)a2), A(a3));
}

static PPRet t_draw3d(const PPArg *a) { RET0; (void)a; fe_menu_draw_3d(); return r; }
static PPRet t_screen(const PPArg *a) { RET0; r.i = (u32)fe_menu_screen(a[0].v.i); return r; }
static PPRet t_tpos(const PPArg *a) { RET0; fe_title_pos_calc(a[0].v.i, a[1].v.i, a[2].v.i, a[3].v.i, a[4].v.i); return r; }
const PPPortInfo fe_803ADDA8 = { "fe_menu_draw_3d", 0x803ADDA8u, "", 'v', 32, t_draw3d, 'h' };
const PPPortInfo fe_803AE1C0 = { "fe_menu_screen", 0x803AE1C0u, "i", 'i', 32, t_screen, 'h' };
static PPRet t_ocs16(const PPArg *a) { RET0; r.i = (u32)fe_object_create_s16(a[0].v.i, a[1].v.i, a[2].v.i, a[3].v.i); return r; }
const PPPortInfo fe_8008E398 = { "object_create_s16", 0x8008E398u, "iiii", 'i', 32, t_ocs16, 'h' };
const PPPortInfo fe_800A6244 = { "title_pos_calc", 0x800A6244u, "iiiii", 'v', 32, t_tpos, 'h' };

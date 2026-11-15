/* gamecore/boot/boot_mode.c — front-end overlay (image A) functions of the
 * SELECT MODE screen (front-end state 0x40), hand-ported 1:1 from the ROM
 * disassembly (tools/playable/mdis.py ADDR fn --dump
 * gamecore/frontend/fixtures/mode.bin.gz) in the boot reach order (docs/072
 * sec. 5). They supersede the front-end lane's register-level / mirror-API
 * versions (gamecore/frontend/fe_mode_select.c, fe_t3_gen.c), which the boot
 * run does not use. Registered through boot_overlay_add(.., 1).
 *
 * Data (overlay .data/.bss, all read from the mirror):
 *   0x803B42F4  13 0x40-byte records R[k]: +0 string id (table 0x803B42D4),
 *               +4 object handle (-1 none), +8 f32 highlight, +0xC transform,
 *               +0x30/34/38 f32 x / y / z. R[0..6] are the seven modes
 *               (SINGLE RACE, PRACTICE, GHOST RACE, CIRCUIT, STUNT, OBSTACLE,
 *               BATTLE), the rest the screen's fixed scenery
 *   0x803B4634  s32 set up (the per-frame animation runs while 1)
 *   0x803B4638  s32 snap (the first animation frame jumps to the end values)
 *   0x803B463C  f32 scale   0x803B4640 f32 row spacing
 *   0x803B4644 / 48 / 4C  f32 x0 / y0 / z    0x803B4650 f32 depth
 *   0x803B4678  s8 screen set up (0 -> 0x803998C0)
 *   0x803B4679  s8 mode enabled [players * 7 + mode]
 *   0x803B467C  the screen's sound handle      0x803B469C s32 selection
 *   0x803B46A0  s32 confirm (1 A, 2 back)      0x803B46A4 style word
 *   0x803BAC18  f32 follow speed of the selection bar
 * Globals: 0x8015694C pad-1 edge word (A 1, B 2, start 4, up 0x400, down
 * 0x800), 0x8014A108 s16 players, 0x8014A110 s32 chosen mode, 0x80157244 s8
 * link flag, 0x8002EB94 f32 frame time, 0x80140BDC u8 language. */
#include "boot.h"

#define CI(addr, sig, lbl, n, ...) pp_call_i(addr, sig, lbl, n, ##__VA_ARGS__)
#define CV(addr, sig, lbl, n, ...) pp_call_v(addr, sig, lbl, n, ##__VA_ARGS__)
#define A pp_ai

void fe_marker_follow(u32 spd, u32 pos, f32 tgt, f32 f2);   /* boot_menu.c */

#define MREC   0x803B42F4u
#define MSEL   0x803B469Cu
#define MCONF  0x803B46A0u

static u32 lang(void) { return (u32)(s32)(s8)(pp_ld_u8(0x80140BDCu) - 1); }
static void copy_ident(u32 dst) { CI(0x80007C68u, "iii", "memcpy", 3, A(dst), A(0x8011418Cu), A(0x24)); }
static void bind_text(u32 fp, u32 out, u32 str, u32 hp)
{
    u32 l = lang();
    pp_st_u32(fp + 0x10, 1);
    u32 v = CI(0x800B24ECu, "iiiii", "func_800B24EC", 5, A(str), A(out), A(0), A(l), A(1));
    CV(0x8008D870u, "iii", "func_8008D870", 3, A((u32)(s32)pp_ld_s16(hp)), A(v), A(0xFFFFFFFFu));
}

/* 0x80399394 (mode `item` enabled): the s8 0x803B4679[players * 7 + item];
 * OBSTACLE (5) also needs 0x800F7644 (0x12) (an unlock test). The ROM
 * keeps the result in s0 without saving it (its callers reload s0). */
s32 fe_mode_enabled(s32 item)
{
    PP_FRAME_ROM(fp, 0x18); (void)fp;
    s32 v = pp_ld_s8(0x803B4679u + (u32)(pp_ld_s16(0x8014A108u) * 7) + (u32)item);
    if (item == 5 && CI(0x800F7644u, "i", "func_800F7644", 1, A(0x12)) == 0) v = 0;
    return v;
}
static s32 enabled(s32 i) { return (s32)CI(0x80399394u, "i", "mode_enabled", 1, A((u32)i)); }

/* 0x803998C0 (SELECT MODE set-up, while 0x803B4678 == 0): 0x800B55FC (1),
 * 0x800B8374; the 13 records whose handle is -1 get an identity transform,
 * their string object (0x80092E2C (0x803B42D4[id], 0, language, 1),
 * 0x8008E398 (.., +0xC, -1, 0x42000 for ids 0 / 1 else 0) -> +4) and the
 * style word 0x803B46A4 (0x8008E06C); the scenery texts 0x803B8864 / 886C /
 * 8870 / 8874 bound to R+0x1C6 / 206 / 286 / 306, transforms 0x803B4500 /
 * 4540 / 4580 / 45C0 / 4600 (angle 0x803B952C; 0x800B5940 (0x803B9538) on
 * 4540; scale 0.5 on 4500 / 4580) at x 0x803B9534 / 953C / 9540 / 9544, y
 * 0x803B9530, z 100 (R+0x330: 0, 115, 200); set up 0x803B4634 = snap
 * 0x803B4638 = 1; 0x800B82C8; the screen's sound (0x800B37E8 (0, 0,
 * 0x803B4654, 1) -> 0x803B467C); confirm 0; 0x800B6138; the selection from
 * player 1's car (0x800CDED8 (P0+0x48): 1..6 kept, else 0); set up 1. */
void fe_mode_setup(void)
{
    PP_FRAME_ROM(fp, 0x50);
    CV(0x800B55FCu, "i", "visual_objects_update", 1, A(1));
    CV(0x800B8374u, "", "particle_lifetime_set", 0);
    pp_st_u32(fp + 0x44, pp_ld_u32(0x803B46A4u));
    for (u32 r = MREC; r != 0x803B4634u; r += 0x40) {
        if (pp_ld_s32(r + 4) != -1) continue;
        copy_ident(r + 0xC);
        u32 str = CI(0x80092E2Cu, "iiii", "string_copy_format", 4, A(pp_ld_u32(0x803B42D4u + pp_ld_u32(r) * 4)), A(0), A(lang()), A(1));
        u32 id = pp_ld_u32(r);
        u32 fl = (id == 0 || id == 1) ? 0x42000u : 0u;
        u32 h = CI(0x8008E398u, "iiii", "object_create_s16", 4, A(str), A(r + 0xC), A(0xFFFFFFFFu), A(fl));
        pp_st_u32(r + 4, h);
        CV(0x8008E06Cu, "ii", "func_8008E06C", 2, A((u32)(s32)(s16)h), A(fp + 0x44));
    }
    const u32 R = MREC;
    bind_text(fp, fp + 0x3E, 0x803B8864u, R + 0x1C6);
    bind_text(fp, fp + 0x3E, 0x803B886Cu, R + 0x206);
    const f32 ang = pp_ld_f32(0x803B952Cu), y = pp_ld_f32(0x803B9530u), z = 100.0f;
    copy_ident(0x803B4500u);
    CV(0x800B5898u, "fi", "func_800B5898", 2, pp_af(ang), A(0x803B4500u));
    pp_st_f32(R + 0x234, y);
    pp_st_f32(R + 0x238, z);
    pp_st_u32(R + 0x230, pp_ld_u32(0x803B9534u));
    CV(0x8008B32Cu, "iif", "func_8008B32C", 3, A(0x803B4500u), A(0x803B4500u), pp_af(0.5f));
    copy_ident(0x803B4540u);
    CV(0x800B5898u, "fi", "func_800B5898", 2, pp_af(ang), A(0x803B4540u));
    CV(0x800B5940u, "fi", "func_800B5940", 2, pp_af(pp_ld_f32(0x803B9538u)), A(0x803B4540u));
    pp_st_f32(R + 0x274, y);
    pp_st_f32(R + 0x278, z);
    pp_st_u32(R + 0x270, pp_ld_u32(0x803B953Cu));
    bind_text(fp, fp + 0x3E, 0x803B8870u, R + 0x286);
    copy_ident(0x803B4580u);
    CV(0x800B5898u, "fi", "func_800B5898", 2, pp_af(ang), A(0x803B4580u));
    pp_st_f32(R + 0x2B4, y);
    pp_st_f32(R + 0x2B8, z);
    pp_st_u32(R + 0x2B0, pp_ld_u32(0x803B9540u));
    CV(0x8008B32Cu, "iif", "func_8008B32C", 3, A(0x803B4580u), A(0x803B4580u), pp_af(0.5f));
    copy_ident(0x803B45C0u);
    CV(0x800B5898u, "fi", "func_800B5898", 2, pp_af(ang), A(0x803B45C0u));
    pp_st_f32(R + 0x2F4, y);
    pp_st_f32(R + 0x2F8, z);
    pp_st_u32(R + 0x2F0, pp_ld_u32(0x803B9544u));
    bind_text(fp, fp + 0x3E, 0x803B8874u, R + 0x306);
    copy_ident(0x803B4600u);
    CV(0x800B5898u, "fi", "func_800B5898", 2, pp_af(ang), A(0x803B4600u));
    pp_st_f32(R + 0x334, 115.0f);
    pp_st_f32(R + 0x330, 0.0f);
    pp_st_f32(R + 0x338, 200.0f);
    pp_st_u32(0x803B4634u, 1);
    pp_st_u32(0x803B4638u, 1);
    CV(0x800B82C8u, "", "particle_velocity_set", 0);
    pp_st_u32(0x803B467Cu, CI(0x800B37E8u, "iiii", "sound_control", 4, A(0), A(0), A(0x803B4654u), A(1)));
    pp_st_u32(MCONF, 0);
    CV(0x800B6138u, "", "entity_audio_update", 0);
    u32 v = CI(0x800CDED8u, "i", "func_800CDED8", 1, A(pp_ld_u32(0x8014A160u)));
    pp_st_u32(MSEL, v);
    pp_st_u32(MSEL, v - 1 < 6 ? v : 0);
    pp_st_u8(0x803B4678u, 1);
}

/* 0x803993EC (SELECT MODE per-frame animation while 0x803B4634): per mode k
 * (y from 0x803B4648 stepping down by spacing * scale per enabled mode) the
 * highlight R[k]+8 eases (rate 0x803B9520 * dt) up to 0x803B9524 when
 * selected / down to 0 (snap with 0x803B4638), identity transform,
 * position (0x803B4644, y, 0x803B464C; y follows the target by at most 180 *
 * dt unless snapping), angle highlight - 0x803B951C (0x800B5898), the text
 * style 0x803B8884 (lit) / 0x803B8894 (0x800B24EC / 0x8008D870 on R[k]+6),
 * shown (0x8008B0D8) or hidden (0x8008AE8C) by 0x80399394. Then the spinning
 * selection bar 0x803B44C0 (angle R+0x1C8 += 0x803B9528 * dt modulo, at x0 -
 * 80, the selected row's y projected (y * depth / z), following its target
 * at speed 0x803BAC18 (fe_marker_follow) unless snapping; 0x8008D6B0
 * identity, 0x800B5940, 0x800B5898 (0x803B951C), scale 0.4); snap 0. */
void fe_mode_animate(void)
{
    PP_FRAME_ROM(fp, 0x60);
    if (pp_ld_u32(0x803B4634u) == 0) return;
    const u32 dt = 0x8002EB94u, snap = 0x803B4638u;
    f32 f20 = pp_ld_f32(0x803B4648u);
    const f32 f30 = pp_ld_f32(0x803B951Cu), f28 = pp_ld_f32(0x803B9520u), f24 = 180.0f, f26 = 0.0f;
    const f32 f22 = pp_ld_f32(0x803B9524u);
    u32 r = MREC;
    for (s32 k = 0; k != 7; k++, r += 0x40) {
        if ((u32)k == pp_ld_u32(MSEL)) {
            f32 f0 = pp_ld_f32(r + 8);
            pp_st_f32(fp + 0x3C, f20);
            if (f0 < f22) { pp_st_f32(r + 8, f0 + f28 * pp_ld_f32(dt)); f0 = pp_ld_f32(r + 8); }
            if (f22 < f0) pp_st_f32(r + 8, f22);
            else if (pp_ld_u32(snap) == 1) pp_st_f32(r + 8, f22);
        } else {
            f32 f0 = pp_ld_f32(r + 8);
            if (f26 < f0) { pp_st_f32(r + 8, f0 - f28 * pp_ld_f32(dt)); f0 = pp_ld_f32(r + 8); }
            if (f0 < f26) pp_st_f32(r + 8, f26);
            else if (pp_ld_u32(snap) == 1) pp_st_f32(r + 8, f26);
        }
        copy_ident(r + 0xC);
        CI(0x80007C68u, "iii", "memcpy", 3, A(fp + 0x44), A(r + 0x30), A(0xC));
        u32 sn = pp_ld_u32(snap);
        pp_st_f32(r + 0x34, f20);
        pp_st_u32(r + 0x30, pp_ld_u32(0x803B4644u));
        pp_st_u32(r + 0x38, pp_ld_u32(0x803B464Cu));
        if (sn == 0) {
            f32 f2 = pp_ld_f32(fp + 0x48), f0 = pp_ld_f32(r + 0x34);
            if (f2 + f24 * pp_ld_f32(dt) < f0) { pp_st_f32(r + 0x34, f2 + f24 * pp_ld_f32(dt)); f0 = pp_ld_f32(r + 0x34); }
            if (f0 < f2 - f24 * pp_ld_f32(dt)) pp_st_f32(r + 0x34, f2 - f24 * pp_ld_f32(dt));
        }
        CV(0x800B5898u, "fi", "func_800B5898", 2, pp_af(pp_ld_f32(r + 8) - f30), A(r + 0xC));
        bind_text(fp, fp + 0x36, f30 < pp_ld_f32(r + 8) ? 0x803B8884u : 0x803B8894u, r + 6);
        if (enabled(k) == 0) {
            CV(0x8008AE8Cu, "iii", "model_data_load", 3, A(pp_ld_u32(r + 4)), A(0), A(0xF));
        } else {
            CV(0x8008B0D8u, "iii", "model_transform_setup", 3, A(pp_ld_u32(r + 4)), A(0), A(0xF));
            f20 = f20 - pp_ld_f32(0x803B4640u) * pp_ld_f32(0x803B463Cu);
        }
    }
    CI(0x80007C68u, "iii", "memcpy", 3, A(fp + 0x44), A(0x803B44E4u), A(0xC));
    const u32 R = MREC, bar = 0x803B44C0u;
    {
        f32 f2 = pp_ld_f32(0x803B9528u);
        pp_st_f32(R + 0x1C8, pp_ld_f32(R + 0x1C8) + f2 * pp_ld_f32(dt));
        f32 f0 = pp_ld_f32(R + 0x1C8);
        if (f2 < f0) pp_st_f32(R + 0x1C8, f0 - f2);
    }
    CV(0x8008D6B0u, "ii", "math_utility", 2, A(0x8011418Cu), A(bar));
    pp_st_f32(R + 0x1F0, pp_ld_f32(0x803B4644u) - 80.0f);
    {
        f32 d = pp_ld_f32(0x803B4650u);
        pp_st_f32(R + 0x1F8, d);
        pp_st_f32(R + 0x1F4, (pp_ld_f32(fp + 0x3C) * d) / pp_ld_f32(0x803B464Cu));
    }
    if (pp_ld_u32(snap) == 0) fe_marker_follow(0x803BAC18u, R + 0x1F4, pp_ld_f32(fp + 0x48), pp_ld_f32(0x803B463Cu));
    CV(0x800B5940u, "fi", "func_800B5940", 2, pp_af(pp_ld_f32(R + 0x1C8)), A(bar));
    CV(0x800B5898u, "fi", "func_800B5898", 2, pp_af(f30), A(bar));
    CV(0x8008B32Cu, "iif", "func_8008B32C", 3, A(bar), A(bar), pp_af(0.4f));
    pp_st_u32(snap, 0);
}

/* the three identical exit sequences of 0x80399D10: the 7 mode objects
 * released (0x80090254 ((s16) h), then -1), not set up (0x803B4634 = 0), the
 * screen's sound stopped (0x800B358C), 0x800B557C, 0x803B4678 = 0 */
static void mode_exit(void)
{
    for (u32 r = MREC; r != 0x803B4634u; r += 0x40) {
        s32 h = pp_ld_s32(r + 4);
        if (h == -1) continue;
        CV(0x80090254u, "i", "sound_call_minimal", 1, A((u32)(s32)(s16)h));
        pp_st_u32(r + 4, 0xFFFFFFFFu);
    }
    pp_st_u32(0x803B4634u, 0);
    u32 snd = pp_ld_u32(0x803B467Cu);
    if (snd != 0) {
        CV(0x800B358Cu, "i", "sound_stop", 1, A(snd));
        pp_st_u32(0x803B467Cu, 0);
    }
    CV(0x800B557Cu, "", "ambient_sounds_clear", 0);
    pp_st_u8(0x803B4678u, 0);
}

/* 0x80399D10 (SELECT MODE, front-end state 0x40). Entry while the "entered"
 * flag 0x801174BC != 1: entered from itself -> flag 1; else straight on to
 * 0x4000 (if the flag was 0x4000) or SELECT TRACK 0x80. Set up once
 * (0x803998C0); the selection moves down to an enabled mode (0x80399394);
 * the animation 0x803993EC; pad-1 edges 0x8015694C: A / B -> confirm 1, start
 * -> confirm 2 (0x800B5FC4 (edges)), up / down move to the previous / next
 * enabled mode with wrap (0x800B5F4C (edges)). A player whose car's pad
 * (0x800A361C) is gone, or the link flag 0x80157244: exit to the players
 * screen 0x20 / state 4. Confirm 1: the chosen mode -> 0x8014A110, state
 * 0x80 (CIRCUIT 3: 0x4000); confirm 2: back to the players screen 0x20. */
void fe_mode_screen(void)
{
    PP_FRAME_ROM(fp, 0xB0);
    u32 e = pp_ld_u32(0x801174BCu);
    if (e != 1) {
        if (pp_ld_u32(0x801174B4u) == e) pp_st_u32(0x801174BCu, 1);
        else {
            CV(0x800B5570u, "i", "set_next_game_state", 1, A(e == 0x4000 ? 0x4000 : 0x80));
            return;
        }
    }
    if (pp_ld_s8(0x803B4678u) == 0) CV(0x803998C0u, "", "mode_setup", 0);
    if (enabled(pp_ld_s32(MSEL)) == 0) {
        do {
            s32 a = pp_ld_s32(MSEL) + 1;
            pp_st_u32(MSEL, (u32)a);
            if (a >= 7) { pp_st_u32(MSEL, 0); a = 0; }
            if (enabled(a)) break;
        } while (1);
    }
    CV(0x803993ECu, "", "mode_animate", 0);
    u32 ed = pp_ld_u32(0x8015694Cu);
    if (ed & 3) {
        CV(0x800B5FC4u, "i", "resource_type_select", 1, A(ed));
        pp_st_u32(MCONF, 1);
    } else if (ed & 4) {
        CV(0x800B5FC4u, "i", "resource_type_select", 1, A(ed));
        pp_st_u32(MCONF, 2);
    } else if (ed & 0x400) {
        CV(0x800B5F4Cu, "i", "audio_distance_atten", 1, A(ed));
        for (;;) {
            s32 a = pp_ld_s32(MSEL) - 1;
            pp_st_u32(MSEL, (u32)a);
            if (a < 0) { a = 6; pp_st_u32(MSEL, 6); }
            if (enabled(a)) break;
        }
    } else if (ed & 0x800) {
        CV(0x800B5F4Cu, "i", "audio_distance_atten", 1, A(ed));
        for (;;) {
            s32 a = pp_ld_s32(MSEL) + 1;
            pp_st_u32(MSEL, (u32)a);
            if (a >= 7) { pp_st_u32(MSEL, 0); a = 0; }
            if (enabled(a)) break;
        }
    }
    for (s32 i = 0; i < pp_ld_s16(0x8014A108u); i++) {
        u32 rec = 0x8014A118u + 0x4Cu * (u32)i;
        u32 v = pp_ld_u32(pp_ld_u32(pp_ld_u32(rec + 0x48)) + 8);
        if (v == 0) continue;
        pp_st_u32(fp + 0x70, rec);
        if (CI(0x800A361Cu, "i", "func_800A361C", 1, A(pp_ld_u8(pp_ld_u32(v) + 0x10))) != 0) {
            mode_exit();
            CV(0x800B5570u, "i", "set_next_game_state", 1, A(0x20));
            return;
        }
    }
    if (pp_ld_s8(0x80157244u) != 0) {
        mode_exit();
        CV(0x800B5570u, "i", "set_next_game_state", 1, A(4));
        return;
    }
    if (pp_ld_u32(MCONF) == 0) return;
    mode_exit();
    u32 c = pp_ld_u32(MCONF);
    if (c == 1) {
        u32 sel = pp_ld_u32(MSEL);
        if (sel < 7) {
            pp_st_u32(0x8014A110u, sel);
            CV(0x800B5570u, "i", "set_next_game_state", 1, A(sel == 3 ? 0x4000 : 0x80));
        }
    } else if (c == 2) {
        CV(0x800B5570u, "i", "set_next_game_state", 1, A(0x20));
    }
    pp_st_u32(MCONF, 0);
}

#define RET0 PPRet r; memset(&r, 0, sizeof r)
static PPRet t_screen(const PPArg *a) { RET0; (void)a; fe_mode_screen(); return r; }
static PPRet t_setup(const PPArg *a) { RET0; (void)a; fe_mode_setup(); return r; }
static PPRet t_anim(const PPArg *a) { RET0; (void)a; fe_mode_animate(); return r; }
static PPRet t_en(const PPArg *a) { RET0; r.i = (u32)fe_mode_enabled((s32)a[0].v.i); return r; }
const PPPortInfo fe_80399D10 = { "fe_mode_screen", 0x80399D10u, "", 'v', 32, t_screen, 'h' };
const PPPortInfo fe_803998C0 = { "fe_mode_setup", 0x803998C0u, "", 'v', 32, t_setup, 'h' };
const PPPortInfo fe_803993EC = { "fe_mode_animate", 0x803993ECu, "", 'v', 32, t_anim, 'h' };
const PPPortInfo fe_80399394 = { "fe_mode_enabled", 0x80399394u, "i", 'i', 32, t_en, 'h' };

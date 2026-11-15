/* gamecore/frontend/fe10_ptcir.c — lane b13a "playthrough" (docs/095): the CIRCUIT select screen
 * (front-end state 0x4000, ovl1 image A), hand-ported 1:1 from the ROM disassembly
 * (tools/playable/mdis.py ADDR fn --dump gamecore/frontend/fixtures/mainmenu.bin.gz). Every ROM store and
 * call is kept in ROM order, every value is read from the mirror (no ROM data compiled in). Registered
 * (origin 'A') through gamecore/ported/hand/playthru_adapters.c (fe10_ptcir_entries).
 *
 * Globals (ovl1 data):
 *   0x803B30C0..0x803B33C0  12 model records of 0x40 bytes: +0 s32 text index, +4 s32 model handle
 *                           (-1 = none), +6 s16 its text handle, +8 f32 highlight, +0xC 0x24-byte
 *                           transform, +0x30 / +0x34 / +0x38 f32 position, +0x3C u8 alpha
 *   0x803B33C0 s32 models built   0x803B33C4 s32 "snap" (first frame)   0x803B33C8 f32 scale
 *   0x803B33CC f32 row pitch      0x803B33D0 f32 x   0x803B33D4 / 0x803B33D8 f32 visible y range
 *   0x803B33DC / 0x803B33E0 f32   0x803B33E4 blit list   0x803B3408 s32 blit handle
 *   0x803B340C s8 set up          0x803B3410 s32 leave request (1 forward, 2 back)
 *   0x803B3414 s8 confirm dialog  0x803B3418 s8 second dialog  0x803B341C / 0x803B3420 s8
 *   0x803B3424 / 0x803B3428 s8 circuit kinds offered   0x803B342C s8 "circuit complete" spin
 *   0x803B3430 / 0x803B343C text tables   0x803B3448 / 0x803B344C s32 trophy model / text handle
 *   0x803B3450 / 0x803B3458 / 0x803B345C colour words   0x803B9A50 trophy transform
 *   0x803B9A80..0x803B9A8C s16 layout   0x803BA228 / 0x803BA22C f32 follow speeds
 *   0x803BACF0 s32 box handle   0x803BACF8 s32 cursor row (0..3)   0x803BAD38 s32 circuit index
 *   0x803BAD90 circuit progress record pointer (+4 u8 started, +9 s8 race)   0x803BADC4 s8 YES/NO
 * Globals (main): 0x801174B4 / B8 / BC game state / next / entry latch, 0x8015694C edge buttons,
 *   0x8014A108 s16 players, 0x8014A110 game mode, 0x8014A118 + 0x4C k player records (+0x48 profile),
 *   0x801543D4 u8 the master player, 0x80140BDC u8 language, 0x8002EB94 f32 frame time,
 *   0x8011418C identity transform, 0x80157244 s8 link flag.
 *
 * Functions:
 *   0x8039A448 fe_cir_row_ok (row a0): row 3 needs the master profile's +8 word 0; row 0 needs
 *              s8 0x803B3424, row 1 s8 0x803B3428; every other row (2, and 3 when allowed) 1.
 *   0x8039A4D4 fe_cir_models: per-frame model animation (highlight, scroll, alpha, the two
 *              circuit-kind sub-models of rows 1 / 2, the trophy 0x803B3240+0x1C8..).
 *              Uses f28 = 0 it sets itself and the caller's s0..s7 / f20..f30 unsaved.
 *   0x8039B00C fe_cir_leave: releases the 12 models' text handles (0x80090254 only while a state
 *              bit of 0x7C03FFFE is set), the blit 0x803B3408 (0x800B358C), the box 0x803BACF0
 *              (0x800DC720), the trophy handles, 0x800B557C; clears 0x803B33C0 / 0x803B340C.
 *   0x8039B560 fe_cir_build: the 12 records' texts / models and the 5 fixed sub-models.
 *   0x8039BB80 fe_cir_layout: box widths from the circuit-kind and player-name texts.
 *   0x8039BE48 fe_cir_setup: per-player 0x800CDA90, circuit progress, trophy, the three builders,
 *              the box (0x800B3B4C) and the blit list (0x800B37E8).
 *   0x8039C140 fe_cir_screen: the state-0x4000 handler.
 *   0x803A5948 fe_cir_draw: the blit Info callback (a0 = the blit, spilled only; returns 1).
 *   0x8039B120 unl_circuit_progress: circuit kinds offered and unlock bytes from the progress record.
 *   0x8039B908 / 0x8039B988 / 0x8039BA28 / 0x8039BAE0 fe_cir_str_*: the layout / draw text builders
 *              (buffer[, player]; ROM s0 [, s1 / s2]).
 *
 * Implicit interfaces (batch 14, docs/104): fe_cir_layout's ovl1 helpers 0x8039BAE0 / 0x8039BA28 take the text
 * buffer in s0, 0x8039B988 (buffer, player) in s0 / s2 and 0x8039B908 (buffer, player) in s0 / s1 (the ROM's
 * delay-slot moves before each jal): the C calls below pass (buffer[, player]); the register maps are the oracle
 * target's IPA field (test/fe10_t_ptcir.inc) and belong in gamecore/ported/test/ipa_maps.txt.
 *
 * fe10-mutate targets: cir_row,cir_models,cir_leave,cir_build,cir_layout,cir_setup,cir_screen,cir_unl,cir_s908,cir_s988,cir_sa28,cir_sae0,cir_code ; funcs: fe_cir_row_ok,fe_cir_models,follow_speed,fe_cir_leave,fe_cir_build,fe_cir_layout,fe_cir_setup,fe_cir_screen,lang,prof,txt,maxw,step_row,row_ok,fe_cir_unl_progress,fe_cir_str_908,fe_cir_str_988,fe_cir_str_a28,fe_cir_str_ae0,fe_cir_code_input,code_sfx,strcpy_,strcat_,sprintf_,str_ */
#include "ported/rt/pp_rt.h"
#include <string.h>
#include <math.h>

#define CI(addr, sig, lbl, n, ...) pp_call_i(addr, sig, lbl, n, ##__VA_ARGS__)
#define CV(addr, sig, lbl, n, ...) pp_call_v(addr, sig, lbl, n, ##__VA_ARGS__)
#define A pp_ai
#define AF pp_af
#define F pp_ld_f32
#define SF pp_st_f32

#define IDENT    0x8011418Cu
#define DT       0x8002EB94u
#define EDGE     0x8015694Cu
#define NPLAYERS 0x8014A108u
#define REC0     0x8014A118u
#define MODELS   0x803B30C0u
#define MODELS_E 0x803B33C0u
#define BUILT    0x803B33C0u
#define SNAP     0x803B33C4u
#define SCALE    0x803B33C8u
#define PITCH    0x803B33CCu
#define XPOS     0x803B33D0u
#define SETUP    0x803B340Cu
#define LEAVE    0x803B3410u
#define DLG      0x803B3414u
#define DLG2     0x803B3418u
#define KIND0    0x803B3424u
#define KIND1    0x803B3428u
#define SPIN     0x803B342Cu
#define TROPHY   0x803B3448u
#define TROPHYT  0x803B344Cu
#define BOX      0x803BACF0u
#define ROW      0x803BACF8u
#define CIRCUIT  0x803BAD38u
#define PROG     0x803BAD90u
#define YESNO    0x803BADC4u

static u32 lang(void) { return (u32)(s32)(s8)(pp_ld_u8(0x80140BDCu) - 1); }
static u32 prof(u32 k) { return pp_ld_u32(REC0 + 0x48u + 0x4Cu * k); }

/* ---- 0x8039A448 ------------------------------------------------------------------------------ */
u32 fe_cir_row_ok(s32 a0)
{
    if (a0 == 3) {
        u32 w = pp_ld_u32(pp_ld_u32(prof(pp_ld_u8(0x801543D4u))) + 8);
        if (w != 0) return 0;
    }
    if (a0 == 0) return pp_ld_s8(KIND0) != 0;
    if (a0 != 1) return 1;
    return pp_ld_s8(KIND1) != 0;
}
static u32 row_ok(u32 r) { return CI(0x8039A448u, "i", "fe_cir_row_ok", 1, A(r)); }

/* ---- 0x8039B00C ------------------------------------------------------------------------------ */
void fe_cir_leave(void)
{
    PP_FRAME_ROM(sp, 0x18); (void)sp;
    for (u32 s0 = MODELS; s0 != MODELS_E; s0 += 0x40) {
        u32 v0 = pp_ld_u32(s0 + 4);
        if (v0 == 0xFFFFFFFFu) continue;
        if (pp_ld_u32(0x801174B4u) & 0x7C03FFFEu)
            CV(0x80090254u, "i", "sound_call_minimal", 1, A((u32)(s32)(s16)v0));
        pp_st_u32(s0 + 4, 0xFFFFFFFFu);
    }
    pp_st_u32(BUILT, 0);
    u32 a0 = pp_ld_u32(0x803B3408u);
    if (a0 != 0) { CV(0x800B358Cu, "i", "sound_stop", 1, A(a0)); pp_st_u32(0x803B3408u, 0); }
    a0 = pp_ld_u32(BOX);
    if (a0 != 0) { CV(0x800DC720u, "i", "sound_handles_array_clear", 1, A(a0)); pp_st_u32(BOX, 0); }
    u32 v0 = pp_ld_u32(TROPHY);
    if (v0 != 0xFFFFFFFFu) { CV(0x80090254u, "i", "sound_call_minimal", 1, A((u32)(s32)(s16)v0)); pp_st_u32(TROPHY, 0xFFFFFFFFu); }
    v0 = pp_ld_u32(TROPHYT);
    if (v0 != 0xFFFFFFFFu) { CV(0x80090254u, "i", "sound_call_minimal", 1, A((u32)(s32)(s16)v0)); pp_st_u32(TROPHYT, 0xFFFFFFFFu); }
    CV(0x800B557Cu, "", "ambient_sounds_clear", 0);
    pp_st_u8(SETUP, 0);
}

/* the text-table string -> text object (0x800B24EC (table, out, 0, language, 1)) */
static u32 txt(u32 fp, u32 table, u32 out)
{
    u32 a3 = lang();
    pp_st_u32(fp + 0x10, 1);
    return CI(0x800B24ECu, "iiiii", "func_800B24EC", 5, A(table), A(out), A(0), A(a3), A(1));
}

/* ---- 0x8039B560 ------------------------------------------------------------------------------ */
void fe_cir_build(void)
{
    PP_FRAME_ROM(fp, 0x48);
    u32 s7 = fp + 0x44;
    pp_st_u32(s7, pp_ld_u32(0x803B3458u));
    for (u32 s0 = MODELS; s0 != MODELS_E; s0 += 0x40) {
        u32 s1 = s0 + 0xC;
        if (pp_ld_u32(s0 + 4) != 0xFFFFFFFFu) continue;
        CI(0x80007C68u, "iii", "memcpy", 3, A(s1), A(IDENT), A(0x24));
        u32 a2 = lang();
        u32 v0 = CI(0x80092E2Cu, "iiii", "string_copy_format", 4, A(pp_ld_u32(0x803B309Cu + 4u * pp_ld_u32(s0))), A(0), A(a2), A(1));
        u32 v1 = pp_ld_u32(s0);
        u32 a3 = (v1 == 0 || v1 == 1 || v1 == 2) ? 0x00042000u : 0;
        v0 = CI(0x8008E398u, "iiii", "sign_extend_call", 4, A(v0), A(s1), A(0xFFFFFFFFu), A(a3));
        pp_st_u32(s0 + 4, v0);
        CV(0x8008E06Cu, "ii", "func_8008E06C", 2, A((u32)(s32)(s16)v0), A(s7));
    }
    u32 s2 = fp + 0x3E;
    u32 v0 = txt(fp, 0x803B87A8u, s2);
    const u32 s0 = MODELS;
    CV(0x8008D870u, "iii", "func_8008D870", 3, A((u32)(s32)pp_ld_s16(s0 + 0x186)), A(v0), A(0xFFFFFFFFu));
    u32 s1 = 0x803B324Cu;
    CI(0x80007C68u, "iii", "memcpy", 3, A(s1), A(IDENT), A(0x24));
    f32 f22 = F(0x803B9594u);
    CV(0x800B5898u, "fi", "func_800B5898", 2, AF(f22), A(s1));
    {
        u32 a3 = lang();
        pp_st_u32(fp + 0x10, 1);
        SF(s0 + 0x1B4, 115.0f);
        SF(s0 + 0x1B0, 0.0f);
        SF(s0 + 0x1B8, 200.0f);
        v0 = CI(0x800B24ECu, "iiiii", "func_800B24EC", 5, A(0x803B87B8u), A(s2), A(0), A(a3), A(1));
    }
    CV(0x8008D870u, "iii", "func_8008D870", 3, A((u32)(s32)pp_ld_s16(s0 + 0x1C6)), A(v0), A(0xFFFFFFFFu));
    v0 = txt(fp, 0x803B87C0u, s2);
    CV(0x8008D870u, "iii", "func_8008D870", 3, A((u32)(s32)pp_ld_s16(s0 + 0x206)), A(v0), A(0xFFFFFFFFu));
    s1 = 0x803B32CCu;
    CI(0x80007C68u, "iii", "memcpy", 3, A(s1), A(IDENT), A(0x24));
    CV(0x800B5898u, "fi", "func_800B5898", 2, AF(f22), A(s1));
    const f32 f20 = 100.0f, f26 = 0.5f;
    f32 f24 = F(0x803B9598u);
    f32 f10 = F(0x803B959Cu);
    SF(s0 + 0x238, f20);
    SF(s0 + 0x234, f24);
    SF(s0 + 0x230, f10);
    CV(0x8008B32Cu, "iif", "func_8008B32C", 3, A(s1), A(s1), AF(f26));
    s1 = 0x803B330Cu;
    CI(0x80007C68u, "iii", "memcpy", 3, A(s1), A(IDENT), A(0x24));
    CV(0x800B5898u, "fi", "func_800B5898", 2, AF(f22), A(s1));
    CV(0x800B5940u, "fi", "func_800B5940", 2, AF(F(0x803B95A0u)), A(s1));
    {
        u32 a3 = lang();
        f32 f4 = F(0x803B95A4u);
        SF(s0 + 0x274, f24);
        SF(s0 + 0x278, f20);
        pp_st_u32(fp + 0x10, 1);
        SF(s0 + 0x270, f4);
        v0 = CI(0x800B24ECu, "iiiii", "func_800B24EC", 5, A(0x803B87C4u), A(s2), A(0), A(a3), A(1));
    }
    CV(0x8008D870u, "iii", "func_8008D870", 3, A((u32)(s32)pp_ld_s16(s0 + 0x286)), A(v0), A(0xFFFFFFFFu));
    s1 = 0x803B334Cu;
    CI(0x80007C68u, "iii", "memcpy", 3, A(s1), A(IDENT), A(0x24));
    CV(0x800B5898u, "fi", "func_800B5898", 2, AF(f22), A(s1));
    f24 = F(0x803B95A8u);
    f32 f6 = F(0x803B95ACu);
    SF(s0 + 0x2B8, f20);
    SF(s0 + 0x2B4, f24);
    SF(s0 + 0x2B0, f6);
    CV(0x8008B32Cu, "iif", "func_8008B32C", 3, A(s1), A(s1), AF(f26));
    s1 = 0x803B338Cu;
    CI(0x80007C68u, "iii", "memcpy", 3, A(s1), A(IDENT), A(0x24));
    CV(0x800B5898u, "fi", "func_800B5898", 2, AF(f22), A(s1));
    f32 f8 = F(0x803B95B0u);
    SF(s0 + 0x2F4, f24);
    SF(s0 + 0x2F8, f20);
    SF(s0 + 0x2F0, f8);
    pp_st_u32(BUILT, 1);
    pp_st_u32(SNAP, 1);
    CV(0x800B82C8u, "", "particle_velocity_set", 0);
}

/* ---- 0x8039B120 (leaf) ----------------------------------------------------------------------- */
/* the circuit kinds offered from the progress record (+4 started, +8 circuits won, +9 race): kind 0 while
 * the race < the limit s8 0x80154640 and started; kind 1 = started; circuits won > 0 / >= 2 (attract only) /
 * == 3 unlock bytes of the tables 0x80150E88 / 0x80150DDC / 0x80150F7C; won == 2 outside attract hides kind 0 */
void fe_cir_unl_progress(void)   /* 0x8039B120 unl_circuit_progress (renamed: gamecore/unlocks/cheats.c keeps an older, unshipped copy under the ROM name) */
{
    const u32 v1 = pp_ld_u32(PROG);
    u32 v0 = (u32)(pp_ld_s8(v1 + 9) < pp_ld_s8(0x80154640u));
    if (v0 != 0) v0 = (u32)(pp_ld_u8(v1 + 4) != 0);
    pp_st_u8(KIND0, (u8)v0);
    pp_st_u8(KIND1, pp_ld_u8(v1 + 4));
    s32 a0 = pp_ld_s8(v1 + 8);
    if (a0 > 0) {
        pp_st_u8(0x80150E89u, 1);
        pp_st_u8(0x80150DDCu, 1);
        pp_st_u8(0x80150F7Du, 1);
        a0 = pp_ld_s8(v1 + 8);
    }
    if (!(a0 < 2) && pp_ld_s8(0x80156994u) != 0) {
        pp_st_u8(0x80150E8Au, 1);
        pp_st_u8(0x80150DDDu, 1);
        pp_st_u8(0x80150F7Eu, 1);
        a0 = pp_ld_s8(v1 + 8);
    }
    s32 att = pp_ld_s8(0x80156994u);
    if (a0 == 3) {
        pp_st_u8(0x80150E8Bu, 1);
        pp_st_u8(0x80150F7Fu, 1);
    }
    if (att == 0 && pp_ld_s8(v1 + 8) == 2) pp_st_u8(KIND0, 0);
}

/* ---- the layout / draw text helpers (ROM: buffer in s0, player in s1 / s2; see the header) -------- */
#define STRTAB 0x8017A4E0u
static void strcpy_(u32 d, u32 s) { CI(0x800BE6A4u, "ii", "func_800BE6A4", 2, A(d), A(s)); }
static void strcat_(u32 d, u32 s) { CI(0x800BE4F0u, "ii", "func_800BE4F0", 2, A(d), A(s)); }
static void sprintf_(u32 d, u32 f, u32 v) { CI(0x800B4360u, "iii", "func_800B4360", 3, A(d), A(f), A(v)); }
static u32 str_(u32 off) { return pp_ld_u32(pp_ld_u32(STRTAB + 4) + off); }

/* 0x8039B908 (buffer, player): string +0x140, the player's u16 0x80154452 [0x4C p] through format 0x803B87A0,
 * string +0x208 */
void fe_cir_str_908(u32 buf, u32 p)
{
    PP_FRAME_ROM(fp, 0x38);
    strcpy_(buf, str_(0x140));
    const u32 s3 = fp + 0x18;   /* frame */
    sprintf_(s3, 0x803B87A0u, pp_ld_u16(0x80154452u + p * 0x4Cu));
    strcat_(buf, s3);
    strcat_(buf, str_(0x208));
}

/* 0x8039B988 (buffer, player): string +0x134, the name table word +0x10 [the player's byte 0x80154451 [0x4C p]]
 * [u16 (*(table +0xC)) +0x6C], 0x803B879C, string +0x204 */
void fe_cir_str_988(u32 buf, u32 p)
{
    PP_FRAME_ROM(fp, 0x18); (void)fp;
    strcpy_(buf, str_(0x134));
    u32 k = pp_ld_u8(0x80154451u + p * 0x4Cu);
    u32 t = pp_ld_u32(STRTAB + 0x10) + k * 4u;
    u32 i = pp_ld_u16(pp_ld_u32(STRTAB + 0xC) + 0x6C);
    strcat_(buf, pp_ld_u32(t + i * 4u));
    strcat_(buf, 0x803B879Cu);
    strcat_(buf, str_(0x204));
}

/* 0x8039BA28 (buffer): string +0x120, races left (s8 0x80154640 - record +9) through 0x803B8798, then +0x118
 * when exactly 1 left else +0x11C, string +0x124 */
void fe_cir_str_a28(u32 buf)
{
    PP_FRAME_ROM(fp, 0x40);
    strcpy_(buf, str_(0x120));
    const u32 s2 = fp + 0x20;   /* frame */
    sprintf_(s2, 0x803B8798u, (u32)(pp_ld_s8(0x80154640u) - pp_ld_s8(pp_ld_u32(PROG) + 9)));
    strcat_(buf, s2);
    if (pp_ld_s8(0x80154640u) - pp_ld_s8(pp_ld_u32(PROG) + 9) == 1) strcat_(buf, str_(0x118));
    else strcat_(buf, str_(0x11C));
    strcat_(buf, str_(0x124));
}

/* 0x8039BAE0 (buffer): string +0x128, the race (record +9) through 0x803B8794, then +0x118 when the race
 * is 1 else +0x11C, string +0x12C */
void fe_cir_str_ae0(u32 buf)
{
    PP_FRAME_ROM(fp, 0x40);
    strcpy_(buf, str_(0x128));
    const u32 s2 = fp + 0x20;   /* frame */
    sprintf_(s2, 0x803B8794u, (u32)pp_ld_s8(pp_ld_u32(PROG) + 9));
    strcat_(buf, s2);
    if (pp_ld_s8(pp_ld_u32(PROG) + 9) == 1) strcat_(buf, str_(0x118));
    else strcat_(buf, str_(0x11C));
    strcat_(buf, str_(0x12C));
}

/* s16 0x803B9A86 = max (itself, w) */
static void maxw(u32 w)
{
    s32 v1 = pp_ld_s16(0x803B9A86u);
    if ((s32)w < v1) pp_st_s16(0x803B9A86u, (s16)v1);
    else pp_st_s16(0x803B9A86u, (s16)w);
}

/* ---- 0x8039BB80 ------------------------------------------------------------------------------ */
void fe_cir_layout(void)
{
    const u32 s3 = 0x803B9A86u;
    pp_st_s16(s3, 0);
    s32 t6 = pp_ld_s8(KIND1);
    PP_FRAME_ROM(sp, 0xA0);
    pp_st_s16(0x803B9A88u, 0);
    if (t6 != 0) {
        CI(0x800B42F0u, "i", "object_create", 1, A(0xB));
        u32 s6 = sp + 0x50;
        if (pp_ld_s8(KIND0) != 0) {
            pp_st_s16(0x803B9A88u, (s16)(pp_ld_s16(0x803B9A88u) + 0x23));
            u32 v0 = CI(0x800B3FA4u, "ii", "object_manager_update", 2, A(pp_ld_u32(pp_ld_u32(0x8017A4E4u) + 0x10C)), A(0xFFFFFFFFu));
            maxw(v0);
            CV(0x8039BAE0u, "i", "func_8039BAE0", 1, A(s6));
            maxw(CI(0x800B3FA4u, "ii", "object_manager_update", 2, A(s6), A(0xFFFFFFFFu)));
            CV(0x8039BA28u, "i", "func_8039BA28", 1, A(s6));
            maxw(CI(0x800B3FA4u, "ii", "object_manager_update", 2, A(s6), A(0xFFFFFFFFu)));
        } else {
            pp_st_s16(0x803B9A88u, (s16)(pp_ld_s16(0x803B9A88u) + 0xF));
            u32 v0 = CI(0x800B3FA4u, "ii", "object_manager_update", 2, A(pp_ld_u32(pp_ld_u32(0x8017A4E4u) + 0x130)), A(0xFFFFFFFFu));
            maxw(v0);
        }
        u32 v0 = CI(0x800B3F00u, "", "object_type_byte2_get", 0);
        pp_st_s16(0x803B9A88u, (s16)(pp_ld_s16(0x803B9A88u) + (s32)v0 + 0x1E));
        s32 s4 = 0, s7 = 0, np;
        u32 s5 = pp_ld_u8(0x801543D4u);
        for (;;) {
            u32 a1 = pp_ld_u32(prof(s5)) + 0x14;
            CI(0x800BE6A4u, "ii", "func_800BE6A4", 2, A(s6), A(a1));
            s32 w = (s32)CI(0x800B3FA4u, "ii", "object_manager_update", 2, A(s6), A(0xFFFFFFFFu));
            if (!(w < s4)) s4 = w;
            CV(0x8039B988u, "ii", "func_8039B988", 2, A(s6), A(s5));
            w = (s32)CI(0x800B3FA4u, "ii", "object_manager_update", 2, A(s6), A(0xFFFFFFFFu));
            if (!(w < s4)) s4 = w;
            CV(0x8039B908u, "ii", "func_8039B908", 2, A(s6), A(s5));
            w = (s32)CI(0x800B3FA4u, "ii", "object_manager_update", 2, A(s6), A(0xFFFFFFFFu));
            if (!(w < s4)) s4 = w;
            u32 t8 = s5 ^ 1;
            np = pp_ld_s16(NPLAYERS);
            if (np == 1) break;
            s7++;
            s5 = t8;
            if (s7 == 2) break;
        }
        if (!(np < 2)) pp_st_s16(s3, (s16)(s4 + 0xA0));
        else {
            s32 v1 = pp_ld_s16(s3);
            if (s4 < v1) pp_st_s16(s3, (s16)v1);
            else pp_st_s16(s3, (s16)s4);
        }
    }
    pp_st_s16(s3, (s16)(pp_ld_s16(s3) + 0x14));
    s32 v0 = pp_ld_s16(0x803B9A8Cu), t9 = pp_ld_s16(0x803B9A88u);
    s32 t7 = -v0 - t9 + 0xDC;
    s32 t8 = (t7 < 0 ? t7 + 1 : t7) >> 1;
    pp_st_s16(0x803B9A8Au, (s16)(v0 + t8));
}

/* ---- 0x8039BE48 ------------------------------------------------------------------------------ */
void fe_cir_setup(void)
{
    PP_FRAME_ROM(fp, 0x40);
    for (s32 s0 = 0; s0 < pp_ld_s16(NPLAYERS); s0++)
        CV(0x800CDA90u, "ii", "object_byte71_set_sync", 2, A(prof((u32)s0)), A(pp_ld_u32(0x8014A110u)));
    pp_st_u32(CIRCUIT, 0);
    u32 v0 = pp_ld_u32(PROG);
    if (pp_ld_u8(v0 + 4) != 0 && pp_ld_s8(v0 + 9) == 0) {
        pp_st_u8(v0 + 4, 0);
        v0 = pp_ld_u32(PROG);
    }
    pp_st_s16(0x803B9A84u, (s16)pp_ld_s8(v0 + 9));
    if (pp_ld_u8(v0 + 4) != 0) {
        CV(0x800F34D8u, "", "net_session_update", 0);
        u32 t8 = pp_ld_u32(PROG);
        if (!(pp_ld_s8(t8 + 9) < pp_ld_s8(0x80154640u))) {
            s32 k = pp_ld_s8(0x80154451u);
            pp_st_u8(SPIN, 1);
            if (k < 3) {
                u32 s0 = (u32)k * 4u;
                u32 a2 = lang();
                u32 v = CI(0x80092E2Cu, "iiii", "string_copy_format", 4, A(pp_ld_u32(0x803B3430u + s0)), A(0), A(a2), A(1));
                v = CI(0x8008E398u, "iiii", "sign_extend_call", 4, A(v), A(0x803B9A50u), A(0xFFFFFFFFu), A(0));
                pp_st_u32(TROPHY, v);
                a2 = lang();
                v = CI(0x80092E2Cu, "iiii", "string_copy_format", 4, A(pp_ld_u32(0x803B343Cu + s0)), A(0), A(a2), A(1));
                v = CI(0x8008E398u, "iiii", "sign_extend_call", 4, A(v), A(IDENT), A(pp_ld_u32(TROPHY)), A(0x002C6084u));
                pp_st_u32(TROPHYT, v);
                v = txt(fp, 0x803B8750u, fp + 0x32);
                CV(0x8008D870u, "iii", "func_8008D870", 3, A((u32)(s32)pp_ld_s16(TROPHYT + 2)), A(v), A(0xFFFFFFFFu));
                u32 h = pp_ld_u32(TROPHYT);
                SF(0x8012E710u + h * 68u, F(0x803B95B4u));
                CV(0x8008E06Cu, "ii", "func_8008E06C", 2, A((u32)(s32)(s16)h), A(0x803B3450u));
                CV(0x80092BC8u, "ii", "func_80092BC8", 2, A((u32)(s32)pp_ld_s16(TROPHYT + 2)), A(0x803B3450u));
                CV(0x8008B0D8u, "iii", "model_transform_setup", 3, A(pp_ld_u32(TROPHY)), A(0), A(0xF));
                CV(0x8008D6B0u, "ii", "math_utility", 2, A(IDENT), A(0x803B9A50u));
                SF(0x803B9A50u + 0x28, -13.0f);
                SF(0x803B9A50u + 0x24, 0.0f);
                SF(0x803B9A50u + 0x2C, 65.0f);
                CV(0x800B82C8u, "", "particle_velocity_set", 0);
            }
        }
    }
    CV(0x8039B120u, "", "unl_circuit_progress", 0);
    pp_st_u32(ROW, 0);
    pp_st_u8(DLG, 0);
    pp_st_u8(DLG2, 0);
    pp_st_u8(YESNO, 0);
    CV(0x8039BB80u, "", "fe_cir_layout", 0);
    CV(0x800B8374u, "", "particle_lifetime_set", 0);
    CV(0x8039B560u, "", "fe_cir_build", 0);
    pp_st_u32(fp + 0x10, 0xC0);
    pp_st_u32(fp + 0x14, 0);
    pp_st_u32(fp + 0x18, 0);
    pp_st_u32(fp + 0x1C, 0);
    pp_st_u32(BOX, CI(0x800B3B4Cu, "iiiiiiii", "ambient_sound_set", 8, A((u32)-0x14), A(0), A((u32)-10), A(10),
                      A(0xC0), A(0), A(0), A(0)));
    pp_st_u32(0x803B3408u, CI(0x800B37E8u, "iiii", "sound_control", 4, A(0), A(0), A(0x803B33E4u), A(1)));
    pp_st_u8(SETUP, 1);
}

/* cursor step: dir +1 / -1 until fe_cir_row_ok */
static void step_row(u32 s5, s32 dir)
{
    for (;;) {
        s32 a0 = pp_ld_s32(s5) + dir;
        pp_st_s32(s5, a0);
        if (dir > 0) { if (!(a0 < 4)) { pp_st_s32(s5, 0); a0 = 0; } }
        else if (a0 < 0) { pp_st_s32(s5, 3); a0 = 3; }
        if (row_ok((u32)a0) != 0) break;
    }
}

/* ---- 0x8039C140 ------------------------------------------------------------------------------ */
void fe_cir_screen(void)
{
    PP_FRAME_ROM(fp, 0x88);
    u32 t9 = pp_ld_u32(prof(pp_ld_u8(0x801543D4u)));
    u32 t6 = pp_ld_u32(t9 + 0x2C);
    pp_st_u32(PROG, pp_ld_u32(t6) + 0x6F4);
    u32 v0 = pp_ld_u32(0x801174BCu);
    if (v0 != 1) {
        if (pp_ld_u32(0x801174B4u) != v0) { CV(0x800B5570u, "i", "func_800B5570", 1, A(0x80)); return; }
        pp_st_u32(0x801174BCu, 1);
    }
    if (pp_ld_s8(SETUP) == 0) CV(0x8039BE48u, "", "fe_cir_setup", 0);
    const u32 s5 = ROW;
    if (row_ok(pp_ld_u32(s5)) == 0) step_row(s5, 1);
    if (pp_ld_s8(SPIN) != 0) {
        f32 f6 = F(DT), f10 = F(0x803B95B8u);
        f32 f8 = -90.0f * f6;
        f32 f12 = f8 * f10;
        CV(0x80090E9Cu, "fi", "func_80090E9C", 2, AF(f12), A(0x803B9A50u));
        if (pp_ld_u32(EDGE) & 7) {
            u32 h = pp_ld_u32(TROPHY);
            if (h != 0xFFFFFFFFu) { CV(0x80090254u, "i", "sound_call_minimal", 1, A((u32)(s32)(s16)h)); pp_st_u32(TROPHY, 0xFFFFFFFFu); }
            h = pp_ld_u32(TROPHYT);
            if (h != 0xFFFFFFFFu) { CV(0x80090254u, "i", "sound_call_minimal", 1, A((u32)(s32)(s16)h)); pp_st_u32(TROPHYT, 0xFFFFFFFFu); }
            CV(0x800FEC60u, "i", "resource_type_select_simple", 1, A(pp_ld_u32(EDGE)));
            pp_st_u8(SPIN, 0);
            pp_st_u32(SNAP, 1);
        }
    } else if (pp_ld_s8(DLG) != 0) {
        CV(0x8039B214u, "", "func_8039B214", 0);
    } else {
        u32 a1 = pp_ld_u32(EDGE);
        int sel = 0;
        if (a1 & 1) {
            CI(0x80092360u, "iiii", "entity_flags_apply", 4, A(0x2E), A(0), A(1), A(0));
            if (pp_ld_s8(DLG2) != 0) { pp_st_u8(DLG2, 0); pp_st_u8(YESNO, 0); pp_st_u32(SNAP, 1); goto tail; }
            if (row_ok(0) == 0) { pp_st_u32(s5, 2); sel = 1; }
            else { CV(0x800F34D8u, "", "net_session_update", 0); pp_st_u32(LEAVE, 1); goto tail; }
        } else if (a1 & 2) {
            CI(0x80092360u, "iiii", "entity_flags_apply", 4, A(0x25), A(0), A(1), A(0));
            sel = 1;
        } else if (a1 & 4) {
            CI(0x80092360u, "iiii", "entity_flags_apply", 4, A(0x26), A(0), A(1), A(0));
            if (pp_ld_s8(DLG2) != 0) { pp_st_u8(DLG2, 0); pp_st_u8(YESNO, 0); pp_st_u32(SNAP, 1); }
            else pp_st_u32(LEAVE, 2);
        } else if (a1 & 0x400) {
            if (pp_ld_s8(DLG2) == 0) { CV(0x800B5F4Cu, "i", "audio_distance_atten", 1, A(a1)); step_row(s5, -1); }
        } else if (a1 & 0x800) {
            if (pp_ld_s8(DLG2) == 0) { CV(0x800B5F4Cu, "i", "audio_distance_atten", 1, A(a1)); step_row(s5, 1); }
        } else if (a1 & 0x3000) {
            if (pp_ld_s8(DLG2) != 0) {
                CV(0x800B5F88u, "i", "audio_doppler", 1, A(a1));
                pp_st_u8(YESNO, pp_ld_s8(YESNO) == 0);
            } else {
                s32 a0 = pp_ld_s32(s5);
                if (a0 == 2) {
                    CV(0x800B5F88u, "i", "audio_doppler", 1, A(a1));
                    const u32 v1 = CIRCUIT;
                    do {
                        a1 = pp_ld_u32(EDGE);
                        if (a1 & 0x1000) pp_st_s32(v1, pp_ld_s32(v1) - 1);
                        else if (a1 & 0x2000) pp_st_s32(v1, pp_ld_s32(v1) + 1);
                        s32 c = pp_ld_s32(v1);
                        if (c < 0) { pp_st_s32(v1, 3); c = 3; }
                        if (!(c < 4)) { pp_st_s32(v1, 0); c = 0; }
                        v0 = CI(0x800F7564u, "i", "func_800F7564", 1, A((u32)c));
                    } while (v0 == 0);
                } else if (a0 == 1) {
                    CV(0x800B5F88u, "i", "audio_doppler", 1, A(a1));
                    a1 = pp_ld_u32(EDGE);
                    const u32 v1 = 0x803B9A84u;
                    if (a1 & 0x1000) pp_st_s16(v1, (s16)(pp_ld_s16(v1) - 1));
                    else if (a1 & 0x2000) pp_st_s16(v1, (s16)(pp_ld_s16(v1) + 1));
                    s32 c = pp_ld_s16(v1);
                    if (c < 0) { pp_st_s16(v1, (s16)pp_ld_s8(pp_ld_u32(PROG) + 9)); c = pp_ld_s16(v1); }
                    if (pp_ld_s8(pp_ld_u32(PROG) + 9) < c) pp_st_s16(v1, 0);
                }
            }
        }
        if (sel) {
            v0 = pp_ld_u32(s5);
            if (v0 == 0) { CV(0x800F34D8u, "", "net_session_update", 0); pp_st_u32(LEAVE, 1); }
            else if (v0 == 2) {
                if (pp_ld_s8(YESNO) != 0 || pp_ld_s8(KIND0) == 0) {
                    CV(0x800FDF88u, "i", "func_800FDF88", 1, A(pp_ld_u32(CIRCUIT)));
                    CV(0x800F34D8u, "", "net_session_update", 0);
                    pp_st_u32(LEAVE, 1);
                } else if (pp_ld_s8(DLG2) != 0) { pp_st_u8(DLG2, 0); pp_st_u8(YESNO, 0); pp_st_u32(SNAP, 1); }
                else { pp_st_u8(YESNO, 0); pp_st_u8(DLG2, 1); }
            } else if (v0 == 3) {
                pp_st_u8(DLG, 1);
                pp_st_s16(0x803B9A82u, 0);
                pp_st_s16(0x803B9A80u, pp_ld_s16(0x803B9A82u));
                CI(0x800BE6A4u, "ii", "func_800BE6A4", 2, A(0x803BAD98u), A(0x803B8738u));
                pp_st_u8(0x803B341Cu, 0);
                pp_st_u8(0x803B3420u, 0);
            }
        }
    }
tail:;
    s32 a1 = 0;
    if (pp_ld_s16(NPLAYERS) > 0) {
        u32 v1 = REC0;
        do {
            u32 v = pp_ld_u32(pp_ld_u32(pp_ld_u32(v1 + 0x48)) + 8);
            if (v != 0) {
                pp_st_u32(fp + 0x84, (u32)a1);
                pp_st_u32(fp + 0x74, v1);
                if (CI(0x800A361Cu, "i", "func_800A361C", 1, A(pp_ld_u8(pp_ld_u32(v) + 0x10))) != 0) {
                    CV(0x8039B00Cu, "", "fe_cir_leave", 0);
                    CV(0x800B5570u, "i", "func_800B5570", 1, A(0x20));
                    return;
                }
            }
            a1++;
            v1 += 0x4C;
        } while (a1 < pp_ld_s16(NPLAYERS));
    }
    if (pp_ld_s8(0x80157244u) != 0) {
        CV(0x8039B00Cu, "", "fe_cir_leave", 0);
        CV(0x800B5570u, "i", "func_800B5570", 1, A(4));
    } else if (pp_ld_u32(LEAVE) != 0) {
        CV(0x8039B00Cu, "", "fe_cir_leave", 0);
        v0 = pp_ld_u32(LEAVE);
        if (v0 == 1) {
            v0 = pp_ld_u32(s5);
            if (v0 == 0) CV(0x800B5570u, "i", "func_800B5570", 1, A(0x80));
            else if (v0 == 2) CV(0x800B5570u, "i", "func_800B5570", 1, A(0x80));
        } else if (v0 == 2) CV(0x800B5570u, "i", "func_800B5570", 1, A(0x40));
        pp_st_u32(LEAVE, 0);
    }
    CV(0x8039A4D4u, "", "fe_cir_models", 0);
}

/* ---- 0x8039A4D4 ------------------------------------------------------------------------------ */
/* the follow step of the scroll position (record field at pos, speed word spd), shared by the
 * rows and the trophy; returns whether the position was clamped (ROM: sp+0x4B cleared) */
static f32 follow_speed(f32 f14, f32 cur, f32 f30, f32 f18)
{
    f32 f16 = (f14 * f30) / 10.0f;
    f32 f12 = 540.0f * f18;
    f32 f0 = 180.0f * f18;
    if (!(f16 < f12)) f16 = f12;
    if (!(f0 < f16)) f16 = f0;
    (void)cur;
    return f16;
}

void fe_cir_models(void)
{
    const f32 f28 = 0.0f;
    PP_FRAME_ROM(sp, 0x98);
    pp_st_u8(sp + 0x4B, 1);
    SF(sp + 0x4C, f28);
    const u32 fp = sp + 0x3C;
    pp_st_u32(fp, pp_ld_u32(0x803B345Cu));
    if (pp_ld_u32(BUILT) == 0) return;
    if (pp_ld_s8(SPIN) == 1) {
        for (u32 s0 = MODELS; s0 != MODELS_E; s0 += 0x40) {
            if (s0 == 0x803B3240u || s0 == 0x803B32C0u || s0 == 0x803B3340u)
                CV(0x8008B0D8u, "iii", "model_transform_setup", 3, A(pp_ld_u32(s0 + 4)), A(0), A(0xF));
            else {
                pp_st_u8(s0 + 0x3C, 0);
                CV(0x8008AE8Cu, "iii", "model_data_load", 3, A(pp_ld_u32(s0 + 4)), A(0), A(0xF));
            }
        }
        return;
    }
    u32 s0 = MODELS;
    do {
        CV(0x8008B0D8u, "iii", "model_transform_setup", 3, A(pp_ld_u32(s0 + 4)), A(0), A(0xF));
        s0 += 0x40;
    } while (s0 < MODELS_E);
    f32 f22 = F(0x803B33D4u);
    const f32 f30 = 60.0f;
    const f32 f26 = F(0x803B957Cu);
    const u32 s1 = MODELS, s4 = SCALE, s5 = DT, s6 = PITCH, s7 = XPOS;
    const f32 f24 = F(0x803B9580u);
    f32 f18 = 0.0f;
    s0 = MODELS;
    for (u32 s3 = 0; s3 != 4; s3++, s0 += 0x40) {
        if (pp_ld_s8(DLG) != 0 || pp_ld_s8(DLG2) != 0) {
            CV(0x8008AE8Cu, "iii", "model_data_load", 3, A(pp_ld_u32(s0 + 4)), A(0), A(0xF));
            if (s3 == 1) CV(0x8008AE8Cu, "iii", "model_data_load", 3, A(pp_ld_u32(s1 + 0x104)), A(0), A(0xF));
            else if (s3 == 2) CV(0x8008AE8Cu, "iii", "model_data_load", 3, A(pp_ld_u32(s1 + 0x144)), A(0), A(0xF));
            continue;
        }
        u32 s2 = s0 + 0xC;
        if (s3 == pp_ld_u32(ROW)) {
            f32 f0 = F(s0 + 8);
            SF(sp + 0x4C, f22);
            if (f0 < f24) { SF(s0 + 8, f0 + F(0x803B9584u) * F(s5)); f0 = F(s0 + 8); }
            if (f24 < f0) SF(s0 + 8, f24);
            if (pp_ld_u32(SNAP) != 0) SF(s0 + 8, f24);
        } else {
            f32 f0 = F(s0 + 8);
            if (f28 < f0) { SF(s0 + 8, f0 - F(0x803B9588u) * F(s5)); f0 = F(s0 + 8); }
            if (f0 < f28) SF(s0 + 8, f28);
            if (pp_ld_u32(SNAP) != 0) SF(s0 + 8, f28);
        }
        CI(0x80007C68u, "iii", "memcpy", 3, A(sp + 0x54), A(s0 + 0x30), A(0xC));
        f18 = F(s4);
        f32 f8 = F(s7);
        SF(s0 + 0x34, f22);
        SF(s0 + 0x30, -100.0f * f18 + f8);
        SF(s0 + 0x38, F(0x803B33DCu));
        if (pp_ld_u32(SNAP) == 0) {
            f32 f20 = F(sp + 0x58);
            f32 f2 = F(s0 + 0x34);
            f32 f16 = F(0x803BA22Cu);
            f32 f14 = fabsf(f2 - f20);
            if (f16 < (f14 * f30) / 10.0f) f16 = follow_speed(f14, f2, f30, f18);
            if (f20 + f16 * F(s5) < f2) {
                pp_st_u8(sp + 0x4B, 0);
                SF(s0 + 0x34, f20 + f16 * F(s5));
                SF(0x803BA22Cu, f16);
            } else {
                SF(0x803BA22Cu, f16);
                if (f2 < f20 - f16 * F(s5)) {
                    pp_st_u8(sp + 0x4B, 0);
                    SF(s0 + 0x34, f20 - f16 * F(s5));
                    SF(0x803BA22Cu, f16);
                }
            }
        }
        CV(0x8008B32Cu, "iif", "func_8008B32C", 3, A(IDENT), A(s2), AF(f18));
        CV(0x800B5898u, "fi", "func_800B5898", 2, AF(F(s0 + 8) - f26), A(s2));
        if (f26 < F(s0 + 8)) s2 = txt(sp, 0x803B87C8u, sp + 0x42);
        else s2 = txt(sp, 0x803B87D8u, sp + 0x42);
        CV(0x8008D870u, "iii", "func_8008D870", 3, A((u32)(s32)pp_ld_s16(s0 + 6)), A(s2), A(0xFFFFFFFFu));
        {
            f32 f14 = F(s6) * F(s4);
            f32 f0 = F(0x803B33D4u), f2 = F(s0 + 0x34);
            if (f0 + f14 < f2) pp_st_u8(s0 + 0x3C, 0);
            else {
                f32 f12 = F(0x803B33D8u);
                if (f2 < f12 - f14) pp_st_u8(s0 + 0x3C, 0);
                else if (f0 < f2) pp_st_u8(s0 + 0x3C, pp_f2i_u8(255.0f - ((f2 - f0) * 255.0f) / f14));
                else if (f2 < f12) pp_st_u8(s0 + 0x3C, pp_f2i_u8(255.0f - ((f12 - f2) * 255.0f) / f14));
                else pp_st_u8(s0 + 0x3C, 0xFF);
            }
        }
        if (row_ok(s3) == 0) pp_st_u8(s0 + 0x3C, 0);
        pp_st_u8(sp + 0x3F, pp_ld_u8(s0 + 0x3C));
        CV(0x8008E06Cu, "ii", "func_8008E06C", 2, A((u32)(s32)pp_ld_s16(s0 + 6)), A(fp));
        if (s3 == 1 || s3 == 2) {
            const u32 o = s3 == 1 ? 0x100u : 0x140u;            /* the sub-model record s1 + o */
            const u32 tr = s3 == 1 ? 0x803B31CCu : 0x803B320Cu;  /* its transform (record + 0xC) */
            f18 = F(s4);
            SF(s1 + o + 8, F(s0 + 8));
            SF(s1 + o + 0x30, 100.0f * f18 + F(s7));
            SF(s1 + o + 0x34, F(s0 + 0x34));
            SF(s1 + o + 0x38, F(s0 + 0x38));
            CV(0x8008B32Cu, "iif", "func_8008B32C", 3, A(IDENT), A(tr), AF(f18));
            CV(0x800B5898u, "fi", "func_800B5898", 2, AF(F(s1 + o + 8) - f26), A(tr));
            CV(0x8008D870u, "iii", "func_8008D870", 3, A((u32)(s32)pp_ld_s16(s1 + o + 6)), A(s2), A(0xFFFFFFFFu));
            pp_st_u8(s1 + o + 0x3C, pp_ld_u8(s0 + 0x3C));
            CV(0x8008E06Cu, "ii", "func_8008E06C", 2, A((u32)(s32)pp_ld_s16(s1 + o + 6)), A(fp));
            if (row_ok(s3) == 0 || pp_ld_u8(s0 + 0x3C) == 0)
                CV(0x8008AE8Cu, "iii", "model_data_load", 3, A(pp_ld_u32(s1 + o + 4)), A(0), A(0xF));
            else
                CV(0x8008B0D8u, "iii", "model_transform_setup", 3, A(pp_ld_u32(s1 + o + 4)), A(0), A(0xF));
        }
        if (row_ok(s3) == 0) {
            CV(0x8008AE8Cu, "iii", "model_data_load", 3, A(pp_ld_u32(s0 + 4)), A(0), A(0xF));
        } else if (pp_ld_u8(s0 + 0x3C) == 0) {
            CV(0x8008AE8Cu, "iii", "model_data_load", 3, A(pp_ld_u32(s0 + 4)), A(0), A(0xF));
            f22 = f22 - F(s6) * F(s4);
        } else {
            CV(0x8008B0D8u, "iii", "model_transform_setup", 3, A(pp_ld_u32(s0 + 4)), A(0), A(0xF));
            f22 = f22 - F(s6) * F(s4);
        }
    }
    /* the trophy record s1 + 0x1C0 */
    CI(0x80007C68u, "iii", "memcpy", 3, A(sp + 0x54), A(0x803B32B0u), A(0xC));
    {
        f32 f2 = F(0x803B958Cu);
        SF(s1 + 0x1C8, F(s1 + 0x1C8) + f2 * F(s5));
        f32 f0 = F(s1 + 0x1C8);
        if (f2 < f0) SF(s1 + 0x1C8, f0 - f2);
    }
    {
        f32 f0 = F(0x803B33E0u), f6 = F(s7), f2 = F(0x803B33DCu);
        f32 f8 = f6 * f0;
        f18 = F(s4);
        SF(s1 + 0x1F8, f0);
        f32 f6b = -140.0f * f18;
        f32 f4 = f8 / f2;
        f32 f10 = F(sp + 0x4C);
        SF(s1 + 0x1F0, f4 + f6b);
        SF(s1 + 0x1F4, (f10 * f0) / f2);
    }
    if (pp_ld_u32(SNAP) == 0) {
        f32 f20 = F(sp + 0x58), f16 = F(s1 + 0x1F4);
        f32 f2 = F(0x803BA228u);
        f32 f14 = fabsf(f16 - f20);
        if (f2 < (f14 * f30) / 10.0f) f2 = follow_speed(f14, f16, f30, f18);
        if (f20 + f2 * F(s5) < f16) { SF(s1 + 0x1F4, f20 + f2 * F(s5)); SF(0x803BA228u, f2); }
        else if (f16 < f20 - f2 * F(s5)) { SF(s1 + 0x1F4, f20 - f2 * F(s5)); SF(0x803BA228u, f2); }
        else SF(0x803BA228u, 180.0f * f18);
    }
    {
        const u32 t = 0x803B328Cu;
        CV(0x8008B32Cu, "iif", "func_8008B32C", 3, A(IDENT), A(t), AF(f18 * F(0x803B9590u)));
        CV(0x800B5940u, "fi", "func_800B5940", 2, AF(F(s1 + 0x1C8)), A(t));
        CV(0x800B5898u, "fi", "func_800B5898", 2, AF(f26), A(t));
    }
    if (pp_ld_s8(DLG) != 0 || pp_ld_s8(DLG2) != 0) {
        CV(0x8008AE8Cu, "iii", "model_data_load", 3, A(pp_ld_u32(s1 + 0x1C4)), A(0), A(0xF));
        CV(0x8008AE8Cu, "iii", "model_data_load", 3, A(pp_ld_u32(s1 + 0x244)), A(0), A(0xF));
    } else {
        CV(0x8008B0D8u, "iii", "model_transform_setup", 3, A(pp_ld_u32(s1 + 0x1C4)), A(0), A(0xF));
        CV(0x8008B0D8u, "iii", "model_transform_setup", 3, A(pp_ld_u32(s1 + 0x244)), A(0), A(0xF));
    }
    if (pp_ld_s8(sp + 0x4B) == 1) SF(0x803BA22Cu, f28);
    pp_st_u32(SNAP, 0);
}

/* ---- 0x803A5948 (blit Info callback) --------------------------------------------------------- */
s32 fe_cir_draw(u32 a0);

/* ---- dispatch entries ------------------------------------------------------------------------ */
/* ---- 0x8039B214 (frame 0x18; batch 15 final lane F, docs/116): the code-entry dialog of the circuit screen
 * (fe_cir_screen while DLG 0x803B3414 is set). Cursor s16 0x803B9A80 on a 3 x 12 key grid (0..31) or -2 (the
 * delete key); the repeat word 0x80149784, first match only: 0x400 (sound 0x28) -2 -> 21, < 8 -> +24, < 12 -> -2,
 * else -12; 0x800 (0x27) -2 -> 9, < 20 -> +12, < 24 -> -2, else -24; 0x1000 (0x29) -2 -> 31, 24 -> -2, % 12 == 0 ->
 * +11, else -1; 0x2000 (0x2C) -2 -> 24, 31 -> -2, % 12 == 11 -> -11, else +1. Then the edge word 0x8015694C: & 2
 * (sound 0x25): on the delete key the last of the s16 0x803B9A82 characters of the buffer 0x803BAD98 becomes '.' and
 * the two message flags 0x803B341C / 0x803B3420 clear; else (fewer than 20 typed) the key's character (byte
 * *0x80116FE4 + cursor) is appended and, at 20, the code is checked (0x800FE080 (buffer)): 0 -> 0x803B341C = 1,
 * -1 -> 0x803B3420 = 1, else DLG = 0, unl_circuit_progress 0x8039B120, SNAP 0x803B33C4 = 1, s16 0x803B9A84 = s8 +9
 * of the progress record *0x803BAD90. Else & 5: 0x800FEC60 (), DLG = 0, SNAP = 1. Sounds: 0x80092360 (id, 0, 1, 0).
 * s0 / s1 are the caller's registers, used unsaved (not observable). */
#define CODECUR 0x803B9A80u
#define CODEIDX 0x803B9A82u
#define CODEBUF 0x803BAD98u
static void code_sfx(u32 id) { CI(0x80092360u, "iiii", "entity_flags_apply", 4, A(id), A(0), A(1), A(0)); }
void fe_cir_code_input(void)
{
    PP_FRAME_ROM(fp, 0x18);
    (void)fp;
    u32 rp = pp_ld_u32(0x80149784u);
    if (rp & 0x400) {
        code_sfx(0x28);
        s32 v = pp_ld_s16(CODECUR);
        pp_st_u16(CODECUR, (u16)(v == -2 ? 0x15 : v < 8 ? v + 0x18 : v < 12 ? -2 : v - 12));
    } else if (rp & 0x800) {
        code_sfx(0x27);
        s32 v = pp_ld_s16(CODECUR);
        pp_st_u16(CODECUR, (u16)(v == -2 ? 9 : v < 0x14 ? v + 12 : v < 0x18 ? -2 : v - 0x18));
    } else if (rp & 0x1000) {
        code_sfx(0x29);
        s32 v = pp_ld_s16(CODECUR);
        pp_st_u16(CODECUR, (u16)(v == -2 ? 0x1F : v == 0x18 ? -2 : v % 12 == 0 ? v + 11 : v - 1));
    } else if (rp & 0x2000) {
        code_sfx(0x2C);
        s32 v = pp_ld_s16(CODECUR);
        pp_st_u16(CODECUR, (u16)(v == -2 ? 0x18 : v == 0x1F ? -2 : v % 12 == 11 ? v - 11 : v + 1));
    }
    u32 e = pp_ld_u32(EDGE);
    if (e & 2) {
        code_sfx(0x25);
        s32 v = pp_ld_s16(CODECUR);
        if (v == -2) {
            s32 n = pp_ld_s16(CODEIDX);
            if (n <= 0) return;
            pp_st_u16(CODEIDX, (u16)(n - 1));
            pp_st_u8(CODEBUF + (u32)(s32)pp_ld_s16(CODEIDX), 0x2E);
            pp_st_u8(0x803B341Cu, 0);
            pp_st_u8(0x803B3420u, 0);
            return;
        }
        s32 n = pp_ld_s16(CODEIDX);
        if (!(n < 0x14)) return;
        pp_st_u8(CODEBUF + (u32)n, pp_ld_u8(pp_ld_u32(0x80116FE4u) + (u32)v));
        pp_st_u16(CODEIDX, (u16)(n + 1));
        if (pp_ld_s16(CODEIDX) != 0x14) return;
        s32 r = (s32)CI(0x800FE080u, "i", "func_800FE080", 1, A(CODEBUF));
        if (r == 0) { pp_st_u8(0x803B341Cu, 1); return; }
        if (r == -1) { pp_st_u8(0x803B3420u, 1); return; }
        pp_st_u8(DLG, 0);
        CV(0x8039B120u, "", "unl_circuit_progress", 0);
        pp_st_u32(SNAP, 1);
        pp_st_u16(0x803B9A84u, (u16)(s32)pp_ld_s8(pp_ld_u32(PROG) + 9));
        return;
    }
    if (e & 5) {
        CV(0x800FEC60u, "i", "resource_type_select_simple", 1, A(e));
        pp_st_u8(DLG, 0);
        pp_st_u32(SNAP, 1);
    }
}

#define RET0 PPRet r; memset(&r, 0, sizeof r)
static PPRet t_row(const PPArg *a) { RET0; r.i = fe_cir_row_ok((s32)a[0].v.i); return r; }
static PPRet t_models(const PPArg *a) { RET0; (void)a; fe_cir_models(); return r; }
static PPRet t_leave(const PPArg *a) { RET0; (void)a; fe_cir_leave(); return r; }
static PPRet t_build(const PPArg *a) { RET0; (void)a; fe_cir_build(); return r; }
static PPRet t_layout(const PPArg *a) { RET0; (void)a; fe_cir_layout(); return r; }
static PPRet t_setup(const PPArg *a) { RET0; (void)a; fe_cir_setup(); return r; }
static PPRet t_screen(const PPArg *a) { RET0; (void)a; fe_cir_screen(); return r; }
static PPRet t_unl(const PPArg *a) { RET0; (void)a; fe_cir_unl_progress(); return r; }
static PPRet t_code(const PPArg *a) { RET0; (void)a; fe_cir_code_input(); return r; }
static PPRet t_s908(const PPArg *a) { RET0; fe_cir_str_908(a[0].v.i, a[1].v.i); return r; }
static PPRet t_s988(const PPArg *a) { RET0; fe_cir_str_988(a[0].v.i, a[1].v.i); return r; }
static PPRet t_sa28(const PPArg *a) { RET0; fe_cir_str_a28(a[0].v.i); return r; }
static PPRet t_sae0(const PPArg *a) { RET0; fe_cir_str_ae0(a[0].v.i); return r; }
#ifdef FE_CIR_DRAW_PORTED
static PPRet t_draw(const PPArg *a) { RET0; r.i = (u32)fe_cir_draw(a[0].v.i); return r; }
#endif
static const PPPortInfo c_A448 = { "fe_cir_row_ok", 0x8039A448u, "i", 'i', 32, t_row, 'A' };
static const PPPortInfo c_A4D4 = { "fe_cir_models", 0x8039A4D4u, "", 'v', 32, t_models, 'A' };
static const PPPortInfo c_B00C = { "fe_cir_leave", 0x8039B00Cu, "", 'v', 32, t_leave, 'A' };
static const PPPortInfo c_B560 = { "fe_cir_build", 0x8039B560u, "", 'v', 32, t_build, 'A' };
static const PPPortInfo c_BB80 = { "fe_cir_layout", 0x8039BB80u, "", 'v', 32, t_layout, 'A' };
static const PPPortInfo c_BE48 = { "fe_cir_setup", 0x8039BE48u, "", 'v', 32, t_setup, 'A' };
static const PPPortInfo c_C140 = { "fe_cir_screen", 0x8039C140u, "", 'v', 32, t_screen, 'A' };
static const PPPortInfo c_B120 = { "unl_circuit_progress", 0x8039B120u, "", 'v', 32, t_unl, 'A' };
static const PPPortInfo c_B214 = { "fe_cir_code_input", 0x8039B214u, "", 'v', 32, t_code, 'A' };
/* the text helpers: C (buffer[, player]) = ROM s0 [, s1 / s2] (ipa maps 8039B908 s0,s1; 8039B988 s0,s2;
 * 8039BA28 s0; 8039BAE0 s0) */
static const PPPortInfo c_B908 = { "fe_cir_str_908", 0x8039B908u, "ii", 'v', 32, t_s908, 'A' };
static const PPPortInfo c_B988 = { "fe_cir_str_988", 0x8039B988u, "ii", 'v', 32, t_s988, 'A' };
static const PPPortInfo c_BA28 = { "fe_cir_str_a28", 0x8039BA28u, "i", 'v', 32, t_sa28, 'A' };
static const PPPortInfo c_BAE0 = { "fe_cir_str_ae0", 0x8039BAE0u, "i", 'v', 32, t_sae0, 'A' };
#ifdef FE_CIR_DRAW_PORTED
static const PPPortInfo c_5948 = { "fe_cir_draw", 0x803A5948u, "i", 'i', 32, t_draw, 'A' };
#endif
const PPPortInfo *const fe10_ptcir_entries[] = { &c_A448, &c_A4D4, &c_B00C, &c_B560, &c_BB80, &c_BE48, &c_C140, &c_B120, &c_B908, &c_B988, &c_BA28,
    &c_BAE0, &c_B214, NULL };
/* the oracle-validated subset registered in production (batch 15 drafts, docs/104): all twelve, + 0x8039B214 fe_cir_code_input (batch 15 final lane F, docs/116) (V3; fe10 oracle
 * targets cir_*; the text helpers' implicit inputs: ported/test/ipa_maps.txt) */
const PPPortInfo *const fe10_ptcir_validated[] = { &c_A448, &c_A4D4, &c_B00C, &c_B560, &c_BB80, &c_BE48, &c_C140, &c_B120, &c_B908, &c_B988,
    &c_BA28, &c_BAE0, &c_B214, NULL };

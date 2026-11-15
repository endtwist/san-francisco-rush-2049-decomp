/* gamecore/frontend/fe10_ptrum.c — batch 14 post-race ports (docs/105): the pause menu's RUMBLE PAK page, hand-
 * ported 1:1 from the ROM disassembly (dumps/b13a/dis/8010BC84.s). Every ROM store and call kept in ROM order, every
 * value read from the mirror (no ROM data compiled in). Registered (origin 'h') through
 * gamecore/ported/hand/playthru_adapters.c (fe10_ptrum_entries). Oracle: gamecore/frontend/test_fe10.sh (target
 * rum_draw, cases gen_cases_fe10_ptrum.py).
 *
 * 0x8010BC84 pause_rumble_draw (the blit's draw callback, called by the blit list runner 0x800A08D8 through jalr; a0 =
 *   the blit; saves s0..s7, fp; returns 1). hidden = (u32 0x801170FC == 6) ? 0 : 1; when it differs from the blit's
 *   s8 +0x1A the byte is set and 0x80094EC8 (blit) runs (show / hide). A hidden blit draws nothing. Else
 *   render_helper (0); "all paks" = 1, cleared when any player's pak record (0x80144030 + 0x304 u8 0x8014A119
 *   [0x4C p]) has s8 +6 == 0 (no pak). No pak at all: lock (0xA), colour 0x16, the text *(*0x8017A4E4 + 0x388)
 *   centred on x = s16 0x8011712A at y = (s16)(s32 0x8011712C - line height / 2). Then lock (0xB), colour 1 and per
 *   player p (u16 counter): layout L = 0x80117100 + 0x60 players + 0x18 p: x = s16 L-0x4E, y = (s16)(s32 L-0x4C -
 *   line height); colour s32 0x801146AC [p], the name **(0x8014A160 + 0x4C p) + 0x14 centred at (x, y); y += line
 *   height; colour 1, *(*0x8017A4E4 + 0x2A8) (pak s8 +6 == 0) or + 0x2AC centred at (x, y). render_helper (-1).
 *   Text is centred as x - (u32)width >> 1, coordinates truncated to s16.
 *
 * fe10-mutate targets: rum_draw ; funcs: lock,centre,pause_rumble_draw */
#include "ported/rt/pp_rt.h"
#include <string.h>

#define CI(addr, sig, lbl, n, ...) pp_call_i(addr, sig, lbl, n, ##__VA_ARGS__)
#define CV(addr, sig, lbl, n, ...) pp_call_v(addr, sig, lbl, n, ##__VA_ARGS__)
#define A pp_ai

#define MESGQ 0x801461D0u
#define NPL   0x8014A108u

static void lock(u32 font)
{
    CI(0x80007270u, "iii", "osRecvMesg", 3, A(MESGQ), A(0), A(1));
    CI(0x800B4200u, "i", "slot_state_setup", 1, A(font));
    CI(0x800075E0u, "iii", "osSendMesg", 3, A(MESGQ), A(0), A(0));
}

/* text s centred on x: x - (width >> 1), both coordinates s16 */
static void centre(s32 x, s32 y, u32 s)
{
    u32 w = CI(0x800B3FA4u, "ii", "object_manager_update", 2, A(s), A(0xFFFFFFFFu));
    CV(0x800B71D4u, "iii", "state_utility", 3, A((u32)(s32)(s16)((u32)x - (w >> 1))), A((u32)(s32)(s16)y), A(s));
}

static s32 line_h(void) { return (s32)CI(0x800B3F50u, "", "object_bytes_sum_global", 0); }

s32 pause_rumble_draw(u32 blit)
{
    s32 hidden = pp_ld_u32(0x801170FCu) != 6;
    s32 all = 1;
    if (hidden != pp_ld_s8(blit + 0x1A)) {
        pp_st_u8(blit + 0x1A, (u8)hidden);
        CV(0x80094EC8u, "i", "Input_ApplyPadConfig", 1, A(blit));
    }
    if (pp_ld_s8(blit + 0x1A) != 0) return 1;
    CV(0x800B65B4u, "f", "render_helper", 1, pp_af(0.0f));
    s32 n = pp_ld_s16(NPL);
    if (n > 0) {
        u32 p = 0;
        do {
            u32 v = pp_ld_u8(0x8014A118u + 0x4Cu * p + 1);
            p = (p + 1) & 0xFFFF;
            if (pp_ld_s8(0x80144030u + 0x304u * v + 6) == 0) all = 0;
        } while ((s32)p < n);
    }
    if (!all) {
        lock(0xA);
        s32 x = pp_ld_s16(0x8011712Au);
        s32 h = line_h();
        s32 y = (s16)(pp_ld_s32(0x8011712Cu) - h / 2);
        CV(0x800B74A0u, "i", "dispatch_handler", 1, A(0x16));
        centre(x, y, pp_ld_u32(pp_ld_u32(0x8017A4E4u) + 0x388));
    }
    lock(0xB);
    CV(0x800B74A0u, "i", "dispatch_handler", 1, A(1));
    if (pp_ld_s16(NPL) > 0) {
        u32 p = 0;
        do {
            u32 so = 0x18u * p;
            s32 x = pp_ld_s16(0x80117100u + 0x60u * (u32)(s32)pp_ld_s16(NPL) + so - 0x4E);
            s32 h = line_h();
            s32 y = (s16)(pp_ld_s32(0x80117100u + 0x60u * (u32)(s32)pp_ld_s16(NPL) + so - 0x4C) - h);
            CV(0x800B74A0u, "i", "dispatch_handler", 1, A(pp_ld_u32(0x801146ACu + 4u * p)));
            u32 rec = 0x8014A118u + 0x4Cu * p;
            centre(x, y, pp_ld_u32(pp_ld_u32(rec + 0x48)) + 0x14);
            y = (s16)(y + line_h());
            u32 v = pp_ld_u8(rec + 1);
            u32 s = pp_ld_s8(0x80144036u + 0x304u * v) == 0 ? pp_ld_u32(pp_ld_u32(0x8017A4E4u) + 0x2A8)
                                                            : pp_ld_u32(pp_ld_u32(0x8017A4E4u) + 0x2AC);
            CV(0x800B74A0u, "i", "dispatch_handler", 1, A(1));
            centre(x, y, s);
            p = (p + 1) & 0xFFFF;
        } while ((s32)p < pp_ld_s16(NPL));
    }
    CV(0x800B65B4u, "f", "render_helper", 1, pp_af(-1.0f));
    return 1;
}

#define RET0 PPRet r; memset(&r, 0, sizeof r)
static PPRet t_rum(const PPArg *a) { RET0; r.i = (u32)pause_rumble_draw(a[0].v.i); return r; }
static const PPPortInfo e_8010BC84 = { "func_8010BC84", 0x8010BC84u, "i", 'i', 32, t_rum, 'h' };
const PPPortInfo *const fe10_ptrum_entries[] = { &e_8010BC84, NULL };

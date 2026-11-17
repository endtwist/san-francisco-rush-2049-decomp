/*
 * fe10_ptrum — the RUMBLE PAK page of the pause menu.
 *
 * pause_rumble_status_draw is the blit's draw callback (called by the blit list runner 0x800A08D8; returns 1). It is hidden unless the pause kind (0x801170FC) is 6 (updating the blit's hide byte and UpdateBlit on a change).
 * Otherwise it checks whether every player has a pak; with none it draws the string at +0x388 of the text table centred at (0x8011712A, 0x8011712C), then for each player draws the player's name and the pak status line
 * (+0x2A8 without a pak, +0x2AC with one) centred on the player's layout position, in the player's colour.
 *
 * ROM: 0x8010BC84 (928 bytes)  pause_rumble_status_draw
 */
#include "runtime/pp_rt.h"
#include <string.h>

#define CI(addr, sig, lbl, n, ...) pp_call_i(addr, sig, lbl, n, ##__VA_ARGS__)
#define CV(addr, sig, lbl, n, ...) pp_call_v(addr, sig, lbl, n, ##__VA_ARGS__)
#define A pp_ai

#define MESGQ 0x801461D0u
#define NPL   0x8014A108u

static void lock(u32 font)
{
    CI(0x80007270u, "iii", "osRecvMesg", 3, A(MESGQ), A(0), A(1));
    CI(0x800B4200u, "i", "text_font_set", 1, A(font));
    CI(0x800075E0u, "iii", "osSendMesg", 3, A(MESGQ), A(0), A(0));
}

/* text s centred on x: x - (width >> 1), both coordinates s16 */
static void centre(s32 x, s32 y, u32 s)
{
    u32 w = CI(0x800B3FA4u, "ii", "text_width", 2, A(s), A(0xFFFFFFFFu));
    CV(0x800B71D4u, "iii", "text_draw", 3, A((u32)(s32)(s16)((u32)x - (w >> 1))), A((u32)(s32)(s16)y), A(s));
}

static s32 line_h(void) { return (s32)CI(0x800B3F50u, "", "text_line_height", 0); }

s32 pause_rumble_draw(u32 blit)
{
    s32 hidden = pp_ld_u32(0x801170FCu) != 6;
    s32 all = 1;
    if (hidden != pp_ld_s8(blit + 0x1A)) {
        pp_st_u8(blit + 0x1A, (u8)hidden);
        CV(0x80094EC8u, "i", "UpdateBlit", 1, A(blit));
    }
    if (pp_ld_s8(blit + 0x1A) != 0) return 1;
    CV(0x800B65B4u, "f", "text_depth_set", 1, pp_af(0.0f));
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
        CV(0x800B74A0u, "i", "text_color_set", 1, A(0x16));
        centre(x, y, pp_ld_u32(pp_ld_u32(0x8017A4E4u) + 0x388));
    }
    lock(0xB);
    CV(0x800B74A0u, "i", "text_color_set", 1, A(1));
    if (pp_ld_s16(NPL) > 0) {
        u32 p = 0;
        do {
            u32 so = 0x18u * p;
            s32 x = pp_ld_s16(0x80117100u + 0x60u * (u32)(s32)pp_ld_s16(NPL) + so - 0x4E);
            s32 h = line_h();
            s32 y = (s16)(pp_ld_s32(0x80117100u + 0x60u * (u32)(s32)pp_ld_s16(NPL) + so - 0x4C) - h);
            CV(0x800B74A0u, "i", "text_color_set", 1, A(pp_ld_u32(0x801146ACu + 4u * p)));
            u32 rec = 0x8014A118u + 0x4Cu * p;
            centre(x, y, pp_ld_u32(pp_ld_u32(rec + 0x48)) + 0x14);
            y = (s16)(y + line_h());
            u32 v = pp_ld_u8(rec + 1);
            u32 s = pp_ld_s8(0x80144036u + 0x304u * v) == 0 ? pp_ld_u32(pp_ld_u32(0x8017A4E4u) + 0x2A8)
                                                            : pp_ld_u32(pp_ld_u32(0x8017A4E4u) + 0x2AC);
            CV(0x800B74A0u, "i", "text_color_set", 1, A(1));
            centre(x, y, s);
            p = (p + 1) & 0xFFFF;
        } while ((s32)p < pp_ld_s16(NPL));
    }
    CV(0x800B65B4u, "f", "text_depth_set", 1, pp_af(-1.0f));
    return 1;
}

#define RET0 PPRet r; memset(&r, 0, sizeof r)
static PPRet t_rum(const PPArg *a) { RET0; r.i = (u32)pause_rumble_draw(a[0].v.i); return r; }
static const PPPortInfo e_8010BC84 = { "pause_rumble_status_draw", 0x8010BC84u, "i", 'i', 32, t_rum, 'h' };
const PPPortInfo *const fe10_ptrum_entries[] = { &e_8010BC84, NULL };

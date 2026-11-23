/*
 * render_adapters — registers the hand-written render functions for the per-frame graphics-task build.
 *
 * ROM functions reached by the frame build that are replaced here:
 *   0x8010761C  race clock HUD element (rdl_hud.c).
 *   0x800B4360  sprintf wrapper and 0x800BE9E8 text printf (the variadic
 *               ports of rdl_text_sprintf.c and rdl_text_printf.c). They take every argument word the ROM
 *               caller placed, so they can shadow the generated
 *               fcvt_wrapper / music_tempo_adjust entries.
 * rdl_hud.c is compiled into this unit.
 *
 * ROM: none (C helper)
 */
#include "pp_rt.h"
#include "rdl_hud.c"

static PPRet hr_race_clock(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    r.i = (u32)rdl_hud_race_clock(a[0].v.i);
    return r;
}

static const PPPortInfo hri_clock = { "hud_race_clock",   0x8010761Cu, "i",   'i', 32, hr_race_clock,   'h' };
extern const PPPortInfo pp_info_text_sprintf, pp_info_text_printf;
static const PPPortInfo *const pp_hand_render_registry[] = { &hri_clock, &pp_info_text_sprintf, &pp_info_text_printf, 0 };

static const PPPortInfo *const k_vararg_ports[] = { &pp_info_text_sprintf, &pp_info_text_printf, 0 };
const PPPortInfo *const *rdl_hud_vararg_ports(void) { return k_vararg_ports; }

const PPPortInfo *const *hand_render_register(void) { return pp_hand_render_registry; }

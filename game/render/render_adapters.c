/*
 * render_adapters — registers the hand-written render functions for the per-frame graphics-task build.
 *
 * Functions reached by the frame build that are replaced here:
 *   - the race clock HUD element (rdl_hud.c).
 *   - the sprintf wrapper and the text printf (the variadic ports of rdl_text_sprintf.c and rdl_text_printf.c). They take every argument word the
 *     caller placed, so they can shadow the generated fcvt_wrapper / music_tempo_adjust entries.
 * rdl_hud.c is a production source of its own (runtime/Makefile HAND_SRCS); this table is test infrastructure (libgamecore_registry.a).
 *
 * ROM: none (C helper)
 */
#include "runtime/pp_rt.h"

s32 rdl_hud_race_clock(u32 obj);   /* render/rdl_hud.c */

static PPRet hr_race_clock(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    (void)a;
    r.i = (u32)rdl_hud_race_clock(NULL);   /* the clock reads nothing of its blit (rdl_hud.c) */
    return r;
}

static const PPPortInfo hri_clock = { "hud_race_clock",   0x8010761Cu, "i",   'i', 32, hr_race_clock,   'h' };
extern const PPPortInfo pp_info_text_sprintf, pp_info_text_printf;
static const PPPortInfo *const pp_hand_render_registry[] = { &hri_clock, &pp_info_text_sprintf, &pp_info_text_printf, 0 };

static const PPPortInfo *const k_vararg_ports[] = { &pp_info_text_sprintf, &pp_info_text_printf, 0 };
const PPPortInfo *const *rdl_hud_vararg_ports(void) { return k_vararg_ports; }

const PPPortInfo *const *hand_render_register(void) { return pp_hand_render_registry; }
